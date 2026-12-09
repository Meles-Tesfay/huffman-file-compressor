#include "huffman_tree.h"

#include <algorithm>
#include <queue>
#include <vector>

namespace {

struct HeapEntry {
    HuffmanNode* node;
    uint16_t minSymbol;
    uint64_t seq; // Strictly increasing ID guarantees deterministic tie-breaking.
};

struct HeapCompare {
    bool operator()(const HeapEntry& a, const HeapEntry& b) const {
        if (a.node->freq != b.node->freq) {
            return a.node->freq > b.node->freq;
        }
        if (a.minSymbol != b.minSymbol) {
            return a.minSymbol > b.minSymbol;
        }
        return a.seq > b.seq;
    }
};

} // namespace

HuffmanNode* buildHuffmanTree(const FrequencyTable& freqs) {
    std::priority_queue<HeapEntry, std::vector<HeapEntry>, HeapCompare> minHeap;
    uint64_t nextSeq = 0;

    // Insert non-zero entries in ascending byte order (0 to 255).
    for (int i = 0; i < 256; ++i) {
        if (freqs[i] > 0) {
            auto* leaf = new HuffmanNode{static_cast<uint8_t>(i), freqs[i], nullptr, nullptr};
            minHeap.push(HeapEntry{leaf, static_cast<uint16_t>(i), nextSeq++});
        }
    }

    if (minHeap.empty()) {
        return nullptr;
    }

    while (minHeap.size() > 1) {
        HeapEntry left = minHeap.top();
        minHeap.pop();
        HeapEntry right = minHeap.top();
        minHeap.pop();

        auto* parent = new HuffmanNode{
            0,
            left.node->freq + right.node->freq,
            left.node,
            right.node,
        };
        minHeap.push(HeapEntry{parent, std::min(left.minSymbol, right.minSymbol), nextSeq++});
    }

    return minHeap.top().node;
}

void freeHuffmanTree(HuffmanNode* root) {
    if (root == nullptr) {
        return;
    }
    freeHuffmanTree(root->left);
    freeHuffmanTree(root->right);
    delete root;
}
