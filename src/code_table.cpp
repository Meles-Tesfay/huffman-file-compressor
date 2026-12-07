#include "code_table.h"

namespace {

void buildCodeTableHelper(const HuffmanNode* node, const std::string& currentCode, CodeTable& table) {
    if (node == nullptr) {
        return;
    }

    // Leaf node reached
    if (node->left == nullptr && node->right == nullptr) {
        // Edge case: Single-symbol file gets 1-bit code "0"
        table[node->byte] = currentCode.empty() ? "0" : currentCode;
        return;
    }

    buildCodeTableHelper(node->left, currentCode + "0", table);
    buildCodeTableHelper(node->right, currentCode + "1", table);
}

} // namespace

CodeTable generateCodes(const HuffmanNode* root) {
    CodeTable table{}; // Initializes all 256 entries to ""
    if (root == nullptr) {
        return table; // Edge case: Empty file
    }

    buildCodeTableHelper(root, "", table);
    return table;
}
