#include "../src/huffman.h++"
#include <fstream>
#include <cstdint>
#include <string>
#include <stdexcept>

uint64_t hash_file(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);

    if(!file.is_open()) {
        throw std::runtime_error("Cannot open file");
    }

    uint64_t hash = 14695981039346656037ULL;
    char byte;

    while(file.get(byte)) {
        hash ^= static_cast<uint8_t>(byte);
        hash *= 1099511628211ULL;
    }

    if(!file.eof()) {
        throw std::runtime_error("File read failed");
    }

    return hash;
}

int main(void) {

    Huffman::compress_file("README.md", "./tests/README_c.md");

    Huffman::decompress_file("./tests/README_c.md", "./tests/README_d.md");


    bool identical = hash_file("README.md") == hash_file("./tests/README_d.md");

    std::cout << "Hash result: " << identical << "\n";

    return 0;
}

