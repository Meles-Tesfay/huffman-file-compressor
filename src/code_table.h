#ifndef CODE_TABLE_H
#define CODE_TABLE_H

#include <array>
#include <cstdint>
#include <string>

#ifndef HUFFMAN_NODE_DEFINED
#define HUFFMAN_NODE_DEFINED
struct HuffmanNode {
    uint8_t byte = 0;
    uint64_t freq = 0;
    HuffmanNode* left = nullptr;
    HuffmanNode* right = nullptr;
};
#endif

using CodeTable = std::array<std::string, 256>;

// Generates prefix-free binary codes ("0"/"1" strings) for all non-zero symbols.
CodeTable generateCodes(const HuffmanNode* root);

#endif // CODE_TABLE_H
