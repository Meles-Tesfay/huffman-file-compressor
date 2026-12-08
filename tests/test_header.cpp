#include "../src/header.h"
#include "../src/huffman_tree.h"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <string>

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

void writeLE16(std::string& out, uint16_t v) {
    out.push_back(static_cast<char>(v & 0xFFu));
    out.push_back(static_cast<char>((v >> 8) & 0xFFu));
}

void writeLE64(std::string& out, uint64_t v) {
    for (int i = 0; i < 8; ++i) {
        out.push_back(static_cast<char>((v >> (8 * i)) & 0xFFu));
    }
}

} // namespace

int main() {
    // 1. Empty file header (14 bytes total)
    {
        FrequencyTable emptyFreqs{};
        std::ostringstream oss(std::ios::binary);
        assert(writeHeader(oss, 0, emptyFreqs));

        const std::string bytes = oss.str();
        assert(bytes.size() == HUFF_HEADER_FIXED_BYTES);
        assert(bytes.substr(0, 4) == "HUFF");
        for (std::size_t i = 4; i < bytes.size(); ++i) {
            assert(bytes[i] == '\0');
        }

        std::istringstream iss(bytes, std::ios::binary);
        HuffmanHeader decoded;
        assert(readHeader(iss, decoded));
        assert(decoded.originalSize == 0);
        assert(decoded.uniqueSymbols == 0);
        for (uint64_t f : decoded.frequencies) {
            assert(f == 0);
        }
    }

    // 2. Single-symbol header with explicit little-endian verification + trailing bitstream
    {
        FrequencyTable freqs{};
        const uint64_t count = 0x0102030405060708ULL;
        freqs[0xAB] = count;

        std::ostringstream oss(std::ios::binary);
        assert(writeHeader(oss, count, freqs));
        // Simulate compressed bitstream bytes right after the header
        oss.write("\xDE\xAD\xBE\xEF", 4);

        const std::string bytes = oss.str();
        assert(bytes.size() == HUFF_HEADER_FIXED_BYTES + 9 + 4);
        // Verify little-endian originalSize bytes
        assert(static_cast<uint8_t>(bytes[4]) == 0x08);
        assert(static_cast<uint8_t>(bytes[11]) == 0x01);
        // Verify uniqueSymbols == 1 in little-endian
        assert(static_cast<uint8_t>(bytes[12]) == 0x01);
        assert(static_cast<uint8_t>(bytes[13]) == 0x00);
        // Verify entry byte == 0xAB
        assert(static_cast<uint8_t>(bytes[14]) == 0xAB);

        std::istringstream iss(bytes, std::ios::binary);
        uint64_t outSize = 0;
        FrequencyTable outFreqs{};
        assert(readHeader(iss, outSize, outFreqs));
        assert(outSize == count);
        assert(outFreqs[0xAB] == count);

        // Stream must now point exactly at the trailing bitstream
        char tail[4] = {};
        assert(iss.read(tail, 4));
        assert(std::string(tail, 4) == std::string("\xDE\xAD\xBE\xEF", 4));
    }

    // 3. Full 256-symbol header roundtrip + identical Huffman tree reconstruction
    {
        HuffmanHeader hdr;
        hdr.uniqueSymbols = 256;
        for (int i = 0; i < 256; ++i) {
            hdr.frequencies[i] = static_cast<uint64_t>(i) * 17ULL + 1ULL;
            hdr.originalSize += hdr.frequencies[i];
        }

        std::ostringstream oss(std::ios::binary);
        assert(writeHeader(oss, hdr));
        assert(oss.str().size() == HUFF_HEADER_FIXED_BYTES + 256 * 9);

        std::istringstream iss(oss.str(), std::ios::binary);
        HuffmanHeader decoded;
        assert(readHeader(iss, decoded));
        assert(decoded.originalSize == hdr.originalSize);
        assert(decoded.uniqueSymbols == 256);
        assert(decoded.frequencies == hdr.frequencies);

        HuffmanNode* treeOrig = buildHuffmanTree(hdr.frequencies);
        HuffmanNode* treeDecoded = buildHuffmanTree(decoded.frequencies);
        assert(treesEqual(treeOrig, treeDecoded));
        freeHuffmanTree(treeOrig);
        freeHuffmanTree(treeDecoded);
    }

    // 4. Reject invalid/corrupted headers
    {
        // 4a. Wrong magic
        std::string badMagic = "NOPE";
        writeLE64(badMagic, 0);
        writeLE16(badMagic, 0);
        std::istringstream iss1(badMagic, std::ios::binary);
        HuffmanHeader h;
        assert(!readHeader(iss1, h));

        // 4b. Truncated header
        std::istringstream iss2("HUFF\x00\x00", std::ios::binary);
        assert(!readHeader(iss2, h));

        // 4c. uniqueSymbols > 256
        std::string badCount = "HUFF";
        writeLE64(badCount, 10);
        writeLE16(badCount, 257);
        std::istringstream iss3(badCount, std::ios::binary);
        assert(!readHeader(iss3, h));

        // 4d. Duplicate byte entry
        std::string dupByte = "HUFF";
        writeLE64(dupByte, 10);
        writeLE16(dupByte, 2);
        dupByte.push_back('a');
        writeLE64(dupByte, 5);
        dupByte.push_back('a');
        writeLE64(dupByte, 5);
        std::istringstream iss4(dupByte, std::ios::binary);
        assert(!readHeader(iss4, h));

        // 4e. Zero-frequency entry
        std::string zeroFreq = "HUFF";
        writeLE64(zeroFreq, 0);
        writeLE16(zeroFreq, 1);
        zeroFreq.push_back('a');
        writeLE64(zeroFreq, 0);
        std::istringstream iss5(zeroFreq, std::ios::binary);
        assert(!readHeader(iss5, h));

        // 4f. Sum of frequencies != originalSize
        std::string badSum = "HUFF";
        writeLE64(badSum, 99);
        writeLE16(badSum, 1);
        badSum.push_back('a');
        writeLE64(badSum, 5);
        std::istringstream iss6(badSum, std::ios::binary);
        assert(!readHeader(iss6, h));

        // 4g. writeHeader rejects mismatched originalSize
        FrequencyTable f{};
        f['x'] = 10;
        std::ostringstream ossBad(std::ios::binary);
        assert(!writeHeader(ossBad, 99, f));
    }

    std::cout << "All Member 1 (Header) unit tests passed!\n";
    return 0;
}
