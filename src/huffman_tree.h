#ifndef HUFFMAN_TREE_H
#define HUFFMAN_TREE_H

#include <array>
#include <cstdint>

using FrequencyTable = std::array<uint64_t, 256>;

#ifndef HUFFMAN_NODE_DEFINED
#define HUFFMAN_NODE_DEFINED
struct HuffmanNode {
    uint8_t byte = 0;
    uint64_t freq = 0;
    HuffmanNode* left = nullptr;
    HuffmanNode* right = nullptr;

    bool isLeaf() const { return !left && !right; }
};
#endif

/**
 * Constructs an optimal prefix-free Huffman tree from byte frequencies.
 *
 * Deterministic construction per docs/SPEC.md:
 * - Inserts non-zero byte entries in ascending byte order (0 to 255).
 * - Min-heap orders by lowest frequency first, breaking ties deterministically
 *   by insertion/creation sequence order.
 *
 * Edge cases:
 * - Empty frequency table (all counts 0): returns nullptr.
 * - Single unique symbol: returns a single leaf node.
 */
HuffmanNode* buildHuffmanTree(const FrequencyTable& freqs);

/**
 * Recursively frees all nodes in the Huffman tree.
 * Safe to call with nullptr.
 */
void freeHuffmanTree(HuffmanNode* root);

#endif // HUFFMAN_TREE_H
