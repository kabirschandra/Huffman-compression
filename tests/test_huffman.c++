#include <algorithm>
#include <cstdint>
#include <exception>
#include <iostream>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
#include "huffman.h++"

using Bytes = std::vector<uint8_t>;
using Bits = std::vector<bool>;

static void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

static std::string bit_string(const Bits& bits) {
    std::string s;
    for (bool bit : bits) s += bit ? '1' : '0';
    return s;
}

static void round_trip(const Bytes& input) {
    require(!input.empty(), "round_trip requires nonempty input (current API asserts)");
    auto [frequencies, symbols] = Huffman::generate_frequencies_symbols(input);
    require(frequencies.size() == symbols.size(), "frequency/symbol count mismatch");
    require(std::accumulate(frequencies.begin(), frequencies.end(), size_t{0}) == input.size(), "frequency sum mismatch");
    auto tree = Huffman::build_tree(frequencies, symbols);
    const auto codes = Huffman::build_codes_table(tree);
    require(codes.size() == symbols.size(), "code-table size mismatch");
    for (uint8_t symbol : symbols) {
        require(codes.count(symbol) == 1, "missing symbol in code table");
        require(!codes.at(symbol).empty(), "empty Huffman code");
    }
    const Bits encoded = Huffman::encode(input, codes);
    require(!encoded.empty(), "nonempty input produced empty bitstream");
    Bits mutable_encoded = encoded; // current decode signature requires non-const reference
    const Bytes decoded = Huffman::decode(mutable_encoded, tree);
    require(decoded == input, "decoded bytes differ from input");
}

static void test_frequencies() {
    Bytes input = {'A', 'B', 'A', 0, 255, 'B', 'A'};
    auto [frequencies, symbols] = Huffman::generate_frequencies_symbols(input);
    require(symbols == Bytes({'A', 'B', 0, 255}), "symbols should preserve first-seen order");
    require(frequencies == std::vector<size_t>({3, 2, 1, 1}), "incorrect frequencies");
}

static void test_known_distribution() {
    std::vector<size_t> frequencies = {5, 9, 12, 13, 16, 45};
    Bytes symbols = {'A', 'B', 'C', 'D', 'E', 'F'};
    auto tree = Huffman::build_tree(frequencies, symbols);
    const auto codes = Huffman::build_codes_table(tree);
    const std::vector<size_t> expected_lengths = {4, 4, 3, 3, 3, 1};
    size_t weighted_bits = 0;
    for (size_t i = 0; i < symbols.size(); ++i) {
        require(codes.at(symbols[i]).size() == expected_lengths[i], "unexpected known-example code length");
        weighted_bits += frequencies[i] * codes.at(symbols[i]).size();
    }
    require(weighted_bits == 224, "known-example weighted bit count should be 224");
}

static void test_prefix_free() {
    Bytes input;
    for (unsigned i = 0; i < 256; ++i) {
        for (unsigned j = 0; j < (i % 11) + 1; ++j) input.push_back(static_cast<uint8_t>(i));
    }
    auto [frequencies, symbols] = Huffman::generate_frequencies_symbols(input);
    auto tree = Huffman::build_tree(frequencies, symbols);
    const auto codes = Huffman::build_codes_table(tree);
    for (size_t i = 0; i < symbols.size(); ++i) {
        for (size_t j = 0; j < symbols.size(); ++j) {
            if (i == j) continue;
            const auto a = bit_string(codes.at(symbols[i]));
            const auto b = bit_string(codes.at(symbols[j]));
            require(b.compare(0, a.size(), a) != 0, "code is a prefix of another code");
        }
    }
}

static void test_one_symbol() { round_trip(Bytes(1024, 0xA5)); }
static void test_two_symbols() { round_trip(Bytes{'A', 'B', 'A', 'B', 'B', 'A'}); }
static void test_text() {
    const std::string text = "HELLO WORLD! Huffman compression 12345";
    round_trip(Bytes(text.begin(), text.end()));
}
static void test_binary() { round_trip(Bytes{0, 255, 0, 1, 128, 127, 255, 2, 0, 3}); }
static void test_all_bytes() {
    Bytes bytes;
    for (unsigned i = 0; i < 256; ++i) bytes.push_back(static_cast<uint8_t>(i));
    round_trip(bytes);
}
static void test_skewed() {
    Bytes bytes(4096, 'A');
    for (unsigned i = 0; i < 40; ++i) bytes.push_back(static_cast<uint8_t>(i));
    round_trip(bytes);
}
static void test_repeated_builds() {
    for (int i = 0; i < 20; ++i) round_trip(Bytes{'A', 'A', 'B', 'C', 'D', static_cast<uint8_t>(i)});
}
static void test_randomized() {
    std::mt19937 rng(0xC0FFEE); // reproducible
    for (int trial = 0; trial < 150; ++trial) {
        const size_t n = 1 + (rng() % 2000);
        const unsigned alphabet = 1 + (rng() % 256);
        Bytes bytes;
        bytes.reserve(n);
        for (size_t i = 0; i < n; ++i) bytes.push_back(static_cast<uint8_t>(rng() % alphabet));
        round_trip(bytes);
    }
}

int main() {
    struct Test { const char* name; void (*run)(); };
    const Test tests[] = {
        {"frequency counting", test_frequencies},
        {"known Huffman distribution", test_known_distribution},
        {"prefix-free codes", test_prefix_free},
        {"single symbol", test_one_symbol},
        {"two symbols", test_two_symbols},
        {"text round-trip", test_text},
        {"binary round-trip", test_binary},
        {"all 256 byte values", test_all_bytes},
        {"skewed frequencies", test_skewed},
        {"repeated tree construction", test_repeated_builds},
        {"150 randomized round-trips", test_randomized}
    };
    int failed = 0;
    for (const auto& test : tests) {
        try {
            test.run();
            std::cout << "[PASS] " << test.name << '\n';
        } catch (const std::exception& e) {
            ++failed;
            std::cerr << "[FAIL] " << test.name << ": " << e.what() << '\n';
        }
    }
    std::cout << "\n" << (sizeof(tests) / sizeof(tests[0]) - failed)
              << "/" << (sizeof(tests) / sizeof(tests[0])) << " tests passed\n";
    return failed == 0 ? 0 : 1;
}
