#include "../src/huffman_tree.h"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>

namespace {

bool treesEqual(const HuffmanNode* a, const HuffmanNode* b) {
    if (a == nullptr || b == nullptr) {
        return a == b;
    }
    if (a->byte != b->byte || a->freq != b->freq || a->isLeaf() != b->isLeaf()) {
        return false;
    }
    return treesEqual(a->left, b->left) && treesEqual(a->right, b->right);
}

uint64_t weightedPathLength(const HuffmanNode* node, uint64_t depth = 0) {
    if (node == nullptr) {
        return 0;
    }
    if (node->isLeaf()) {
        return node->freq * depth;
    }
    return weightedPathLength(node->left, depth + 1) +
           weightedPathLength(node->right, depth + 1);
}

std::size_t countLeaves(const HuffmanNode* node) {
    if (node == nullptr) {
        return 0;
    }
    if (node->isLeaf()) {
        return 1;
    }
    return countLeaves(node->left) + countLeaves(node->right);
}

} // namespace

int main() {
    // 1. Empty frequency table
    FrequencyTable emptyFreqs{};
    HuffmanNode* emptyTree = buildHuffmanTree(emptyFreqs);
    assert(emptyTree == nullptr);
    freeHuffmanTree(emptyTree);

    // 2. Single-symbol frequency table (including binary edge byte 0xFF)
    FrequencyTable singleFreqs{};
    singleFreqs[0xFF] = 42;
    HuffmanNode* singleTree = buildHuffmanTree(singleFreqs);
    assert(singleTree != nullptr);
    assert(singleTree->isLeaf());
    assert(singleTree->byte == 0xFF);
    assert(singleTree->freq == 42);
    freeHuffmanTree(singleTree);

    // 3. Deterministic tie-breaking: ascending byte order first
    FrequencyTable tiedFreqs{};
    tiedFreqs['b'] = 5;
    tiedFreqs['a'] = 5;
    HuffmanNode* tiedTree = buildHuffmanTree(tiedFreqs);
    assert(tiedTree != nullptr);
    assert(!tiedTree->isLeaf());
    assert(tiedTree->freq == 10);
    assert(tiedTree->left != nullptr && tiedTree->left->isLeaf() && tiedTree->left->byte == 'a');
    assert(tiedTree->right != nullptr && tiedTree->right->isLeaf() && tiedTree->right->byte == 'b');
    freeHuffmanTree(tiedTree);

    // 4. Classic optimal Huffman example: a:5, b:9, c:12, d:13, e:16, f:45
    // Optimal WPL = 45*1 + (12+13)*3 + 16*3 + (5+9)*4 = 45 + 75 + 48 + 56 = 224
    FrequencyTable classicFreqs{};
    classicFreqs['a'] = 5;
    classicFreqs['b'] = 9;
    classicFreqs['c'] = 12;
    classicFreqs['d'] = 13;
    classicFreqs['e'] = 16;
    classicFreqs['f'] = 45;

    HuffmanNode* tree1 = buildHuffmanTree(classicFreqs);
    HuffmanNode* tree2 = buildHuffmanTree(classicFreqs);
    assert(tree1 != nullptr && tree2 != nullptr);
    assert(tree1->freq == 100);
    assert(countLeaves(tree1) == 6);
    assert(weightedPathLength(tree1) == 224);
    assert(treesEqual(tree1, tree2));
    freeHuffmanTree(tree1);
    freeHuffmanTree(tree2);

    // 5. All 256 byte values (0x00..0xFF) present
    FrequencyTable allBytesFreqs{};
    uint64_t expectedTotal = 0;
    for (int i = 0; i < 256; ++i) {
        allBytesFreqs[i] = static_cast<uint64_t>(i + 1);
        expectedTotal += allBytesFreqs[i];
    }
    HuffmanNode* fullTreeA = buildHuffmanTree(allBytesFreqs);
    HuffmanNode* fullTreeB = buildHuffmanTree(allBytesFreqs);
    assert(fullTreeA != nullptr && fullTreeB != nullptr);
    assert(fullTreeA->freq == expectedTotal);
    assert(countLeaves(fullTreeA) == 256);
    assert(treesEqual(fullTreeA, fullTreeB));
    freeHuffmanTree(fullTreeA);
    freeHuffmanTree(fullTreeB);

    std::cout << "All Member 1 (HuffmanTree) unit tests passed!\n";
    return 0;
}
