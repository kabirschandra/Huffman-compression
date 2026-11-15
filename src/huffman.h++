#ifndef HUFFMAN_H
#define HUFFMAN_H
#include <iostream>
#include <vector>
#include <string>
#include <memory>
#include <algorithm>
#include <cassert>
#include <unordered_map>
#include <cstdint>
#include <tuple>



class Huffman {
    private:
    class Node {
        private:
        std::unique_ptr<Node> left = nullptr;
        std::unique_ptr<Node> right = nullptr;
        size_t frequency;
        uint8_t symbol;

        public:
        Node(size_t frequency, uint8_t symbol) {
            this->frequency = frequency;
            this->symbol = symbol; 
            this->left = nullptr;
            this->right = nullptr;
        }
        Node(std::unique_ptr<Node> lhs, std::unique_ptr<Node> rhs) {

            this->frequency = lhs->frequency + rhs->frequency;
            this->symbol = '\0';
            this->left = std::move(lhs);
            this->right = std::move(rhs);
        }


        const Node* get_left(void) const {
            return this->left.get();
        }
        const Node* get_right(void) const {
            return this->right.get();
        }
        size_t get_frequency(void) const {
            return this->frequency;
        }
        void set_frequency(size_t frequency) {
            this->frequency = frequency;
            return;
        }
        uint8_t get_symbol(void) const {
            return this->symbol;
        }
        void set_symbol(uint8_t symbol) {
            this->symbol = symbol;
            return;
        }

    };
    std::unique_ptr<Node> head = nullptr;

    public:
    Huffman(Huffman&&) noexcept = default;
    Huffman& operator=(Huffman&&) noexcept = default;
    Huffman() {

    }
    Huffman(size_t frequency, uint8_t symbol) {
        head = std::make_unique<Node>(frequency, symbol);
    }
    Huffman(Huffman &lhs, Huffman &rhs) {
        head = std::make_unique<Node>(std::move(lhs.head), std::move(rhs.head)); 
    }

    static Huffman build_tree(std::vector<size_t> &frequencies, std::vector<uint8_t> &symbols) {

        assert((frequencies.size() == symbols.size()) && (frequencies.size() != 0));


        std::vector<Huffman> symbolHuffmanList;
        symbolHuffmanList.reserve(symbols.size());

        //Convert to nodes
        for(size_t i = 0; i < frequencies.size(); i++) {
            symbolHuffmanList.emplace_back(frequencies[i], symbols[i]);
        }

        size_t HuffmanIndex = 0;
        //Create Huffman
        for(size_t i = 0; i < frequencies.size() - 1; i++) { //Max needed passes is always n - 1, given n frequencies

            //First min
            auto it1 = std::min_element(symbolHuffmanList.begin(), symbolHuffmanList.end(),
                [](const Huffman &a, const Huffman &b) {
                    return a.head->get_frequency() < b.head->get_frequency();
                }
            );
            size_t minIndex1 = std::distance(symbolHuffmanList.begin(), it1);

            //Temporarily increment min1 so it is not found again
            size_t oldMin1 = it1->head->get_frequency();
            it1->head->set_frequency(SIZE_MAX);


            //Second min
            auto it2 = std::min_element(symbolHuffmanList.begin(), symbolHuffmanList.end(),
                [](const Huffman &a, const Huffman &b) {
                    return a.head->get_frequency() < b.head->get_frequency();
                }
            );
            size_t minIndex2 = std::distance(symbolHuffmanList.begin(), it2);

            //Restore old min
            it1->head->set_frequency(oldMin1);
            
            //Merge Huffmans
            Huffman newHuffman(symbolHuffmanList[minIndex1], symbolHuffmanList[minIndex2]);
            symbolHuffmanList[minIndex1] = std::move(newHuffman);

            it2->head = std::make_unique<Node>(SIZE_MAX, '\0'); //Prevent old frequencies being found again
            HuffmanIndex = minIndex1;
        }
        
        
        return std::move(symbolHuffmanList[HuffmanIndex]);
    }


    static std::unordered_map<uint8_t, std::vector<bool>> build_codes_table(const Huffman &huffmanTree) {

        std::unordered_map<uint8_t, std::vector<bool>> codesTable;


        //Traverse tree and generate map
        auto traverse_tree = [&codesTable](auto& self, const Node* node) -> void {
            static std::vector<bool> code;

            if(node->get_left() == nullptr) {
                //Reached bottom of tree
                codesTable[node->get_symbol()] = code.empty() ? std::vector<bool>{false} : code;
                return;
            }

            //Left = 0
            code.push_back(0);
            self(self, node->get_left()); //Go left
            code.pop_back(); //Going up one level

            //Right = 1
            code.push_back(1);
            self(self, node->get_right()); //Go right
            code.pop_back(); //Going up one level
        };

        traverse_tree(traverse_tree, huffmanTree.head.get());

        return codesTable;
    }


    static std::tuple<std::vector<size_t>, std::vector<uint8_t>> generate_frequencies_symbols(std::vector<uint8_t> sequence) {

        assert(sequence.size() != 0);

        std::vector<size_t> frequencies;
        std::vector<uint8_t> symbols;

        for(uint8_t symbol: sequence) {
            
            auto it = std::find(symbols.begin(), symbols.end(), symbol);
            if(it != symbols.end()) {
                //Found
                size_t index = std::distance(symbols.begin(), it);
                frequencies[index]++;

            } else {
                //Not found
                symbols.push_back(symbol);
                frequencies.push_back(1);
            }
            
        }

        return {frequencies, symbols};
    }


    static std::vector<bool> encode(
        const std::vector<uint8_t>& sequence,
        const std::unordered_map<uint8_t, std::vector<bool>>& codesTable
    ) {
        assert(!sequence.empty());
        assert(!codesTable.empty());

        std::vector<bool> encoded;

        for (uint8_t symbol : sequence) {
            const auto& code = codesTable.at(symbol);

            encoded.insert(
                encoded.end(),
                code.begin(),
                code.end()
            );
        }

        return encoded;
    }

    static std::vector<uint8_t> decode(std::vector<bool> &sequence, const Huffman &tree) {
        
        assert(sequence.size() != 0);
        std::vector<uint8_t> decoded;
        decoded.reserve(sequence.size());

        if(tree.head->get_left() == nullptr) {
            return std::vector<uint8_t>(
                sequence.size(),
                tree.head->get_symbol()
            );
        }

        size_t index = 0;
        auto traverse_tree = [&index, &sequence](auto& self, const Node* node) -> uint8_t {

            if(node->get_left() == nullptr) {
                //Reached bottom of tree
                return node->get_symbol();
            }
            assert(index < sequence.size());
            if(sequence[index] == 0) {
                //Left = 0

                index++;
                return self(self, node->get_left()); //Go left

            } else {
                //Right = 1

                index++;
                return self(self, node->get_right()); //Go right
            }

        };


        while(index <sequence.size()) {

            uint8_t symbol = traverse_tree(traverse_tree, tree.head.get());
            decoded.push_back(symbol);
        }



        return decoded;
    }

};





#endif
