#include "../src/code_table.h"
#include <cassert>
#include <iostream>

int main() {
    // 1. Edge Case: Empty tree (empty file)
    CodeTable emptyTable = generateCodes(nullptr);
    for (const auto& code : emptyTable) {
        assert(code.empty());
    }

    // 2. Edge Case: Single-symbol tree (e.g., "aaaaa")
    HuffmanNode singleNode{'a', 5, nullptr, nullptr};
    CodeTable singleTable = generateCodes(&singleNode);
    assert(singleTable['a'] == "0");

    // 3. Normal Case: Multiple symbols ('a': 5, 'b': 2, 'c': 1)
    HuffmanNode nodeC{'c', 1, nullptr, nullptr};
    HuffmanNode nodeB{'b', 2, nullptr, nullptr};
    HuffmanNode internalBC{0, 3, &nodeC, &nodeB};
    HuffmanNode nodeA{'a', 5, nullptr, nullptr};
    HuffmanNode root{0, 8, &internalBC, &nodeA};

    CodeTable normalTable = generateCodes(&root);
    assert(normalTable['c'] == "00");
    assert(normalTable['b'] == "01");
    assert(normalTable['a'] == "1");

    std::cout << "All Member 3 (CodeTable) unit tests passed!\n";
    return 0;
}
