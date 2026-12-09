#include "file_pipeline.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <memory>
#include <queue>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace {

constexpr std::array<char, 4> kMagic{{'H', 'U', 'F', 'F'}};
constexpr std::size_t kSymbolCount = 256;
constexpr std::size_t kOutputBufferSize = 64 * 1024;

[[noreturn]] void fail(const std::string& message) {
    throw std::runtime_error("decompressFile: " + message);
}

uint64_t readLittleEndian(std::istream& input, std::size_t byteCount, const char* fieldName) {
    uint64_t value = 0;
    for (std::size_t i = 0; i < byteCount; ++i) {
        const int next = input.get();
        if (next == std::char_traits<char>::eof()) {
            fail(std::string("unexpected end of file while reading ") + fieldName);
        }
        value |= static_cast<uint64_t>(static_cast<uint8_t>(next)) << (8 * i);
    }
    return value;
}

uint64_t getFileSize(const std::string& path) {
    std::error_code error;
    const std::uintmax_t size = std::filesystem::file_size(path, error);
    if (error) {
        fail("cannot determine input size: " + error.message());
    }
    if (size > std::numeric_limits<uint64_t>::max()) {
        fail("input file is too large for the .huff format");
    }
    return static_cast<uint64_t>(size);
}

void ensureDistinctPaths(const std::string& inputPath, const std::string& outputPath) {
    std::error_code error;
    if (std::filesystem::equivalent(inputPath, outputPath, error) && !error) {
        fail("input and output refer to the same file");
    }

    const auto inputAbsolute = std::filesystem::absolute(inputPath).lexically_normal();
    const auto outputAbsolute = std::filesystem::absolute(outputPath).lexically_normal();
    if (inputAbsolute == outputAbsolute) {
        fail("input and output paths are the same");
    }
}

struct DecodeNode {
    uint64_t frequency = 0;
    uint16_t minimumSymbol = 0;
    uint64_t creationOrder = 0;
    int symbol = -1;
    DecodeNode* left = nullptr;
    DecodeNode* right = nullptr;

    bool isLeaf() const {
        return left == nullptr && right == nullptr;
    }
};

struct LowerPriority {
    bool operator()(const DecodeNode* lhs, const DecodeNode* rhs) const {
        if (lhs->frequency != rhs->frequency) {
            return lhs->frequency > rhs->frequency;
        }
        if (lhs->minimumSymbol != rhs->minimumSymbol) {
            return lhs->minimumSymbol > rhs->minimumSymbol;
        }
        return lhs->creationOrder > rhs->creationOrder;
    }
};

DecodeNode* buildDecodeTree(
    const std::array<uint64_t, kSymbolCount>& frequencies,
    std::vector<std::unique_ptr<DecodeNode>>& ownedNodes) {
    std::priority_queue<DecodeNode*, std::vector<DecodeNode*>, LowerPriority> queue;
    uint64_t creationOrder = 0;

    // Insert leaves in ascending byte order. Ties are resolved by the lowest
    // byte contained in a subtree, then by creation order. The first popped
    // node becomes the left child, matching the file-format specification.
    for (std::size_t symbol = 0; symbol < kSymbolCount; ++symbol) {
        if (frequencies[symbol] == 0) {
            continue;
        }

        auto leaf = std::make_unique<DecodeNode>();
        leaf->frequency = frequencies[symbol];
        leaf->minimumSymbol = static_cast<uint16_t>(symbol);
        leaf->creationOrder = creationOrder++;
        leaf->symbol = static_cast<int>(symbol);
        queue.push(leaf.get());
        ownedNodes.push_back(std::move(leaf));
    }

    while (queue.size() > 1) {
        DecodeNode* left = queue.top();
        queue.pop();
        DecodeNode* right = queue.top();
        queue.pop();

        auto parent = std::make_unique<DecodeNode>();
        parent->frequency = left->frequency + right->frequency;
        parent->minimumSymbol = std::min(left->minimumSymbol, right->minimumSymbol);
        parent->creationOrder = creationOrder++;
        parent->left = left;
        parent->right = right;
        queue.push(parent.get());
        ownedNodes.push_back(std::move(parent));
    }

    return queue.empty() ? nullptr : queue.top();
}

void addEncodedBitCount(const DecodeNode* node, std::size_t depth, uint64_t& totalBits) {
    if (node->isLeaf()) {
        // A one-symbol alphabet is encoded with the single-bit code "0".
        const uint64_t codeLength = depth == 0 ? 1 : static_cast<uint64_t>(depth);
        const uint64_t maxValue = std::numeric_limits<uint64_t>::max();
        if (node->frequency > (maxValue - totalBits) / codeLength) {
            fail("encoded bit count overflows the supported size");
        }
        totalBits += node->frequency * codeLength;
        return;
    }

    addEncodedBitCount(node->left, depth + 1, totalBits);
    addEncodedBitCount(node->right, depth + 1, totalBits);
}

class BitReader {
public:
    BitReader(std::istream& input, uint64_t expectedBits, uint64_t expectedBytes)
        : input_(input), expectedBits_(expectedBits), expectedBytes_(expectedBytes) {}

    bool readBit(uint8_t& bit) {
        if (bitsRead_ == expectedBits_) {
            return false;
        }

        if (bitOffset_ == 8) {
            const int next = input_.get();
            if (next == std::char_traits<char>::eof()) {
                fail("bitstream ended before the expected number of bits");
            }
            currentByte_ = static_cast<uint8_t>(next);
            lastByte_ = currentByte_;
            bitOffset_ = 0;
            ++bytesRead_;
        }

        bit = static_cast<uint8_t>((currentByte_ >> (7 - bitOffset_)) & 1U);
        ++bitOffset_;
        ++bitsRead_;
        return true;
    }

    void requireBit(uint8_t& bit) {
        if (!readBit(bit)) {
            fail("bitstream contains fewer bits than the frequency table requires");
        }
    }

    void finish() const {
        if (bitsRead_ != expectedBits_ || bytesRead_ != expectedBytes_) {
            fail("bitstream length does not match the frequency table");
        }

        const unsigned usedBitsInLastByte = static_cast<unsigned>(expectedBits_ % 8);
        if (usedBitsInLastByte != 0) {
            const uint8_t paddingMask =
                static_cast<uint8_t>((1U << (8U - usedBitsInLastByte)) - 1U);
            if ((lastByte_ & paddingMask) != 0) {
                fail("non-zero padding bits at the end of the bitstream");
            }
        }
    }

private:
    std::istream& input_;
    uint64_t expectedBits_;
    uint64_t expectedBytes_;
    uint64_t bitsRead_ = 0;
    uint64_t bytesRead_ = 0;
    uint8_t currentByte_ = 0;
    uint8_t bitOffset_ = 8;
    uint8_t lastByte_ = 0;
};

class BufferedOutput {
public:
    explicit BufferedOutput(std::ofstream& output) : output_(output) {}

    void writeByte(uint8_t value) {
        buffer_[used_++] = static_cast<char>(value);
        if (used_ == buffer_.size()) {
            flush();
        }
    }

    void flush() {
        if (used_ == 0) {
            return;
        }
        output_.write(buffer_.data(), static_cast<std::streamsize>(used_));
        if (!output_) {
            fail("failed while writing decompressed output");
        }
        used_ = 0;
    }

private:
    std::ofstream& output_;
    std::array<char, kOutputBufferSize> buffer_{};
    std::size_t used_ = 0;
};

} // namespace

CompressionStats decompressFile(const std::string& inputPath, const std::string& outputPath) {
    const auto startedAt = std::chrono::steady_clock::now();

    std::ifstream input(inputPath, std::ios::binary);
    if (!input) {
        fail("cannot open input file: " + inputPath);
    }
    ensureDistinctPaths(inputPath, outputPath);
    const uint64_t compressedBytes = getFileSize(inputPath);

    std::array<char, kMagic.size()> magic{};
    input.read(magic.data(), static_cast<std::streamsize>(magic.size()));
    if (input.gcount() != static_cast<std::streamsize>(magic.size())) {
        fail("file is too short to contain a .huff header");
    }
    if (magic != kMagic) {
        fail("invalid .huff magic number");
    }

    const uint64_t originalBytes = readLittleEndian(input, 8, "original size");
    const uint64_t uniqueSymbols = readLittleEndian(input, 2, "unique-symbol count");
    if (uniqueSymbols > kSymbolCount) {
        fail("unique-symbol count exceeds 256");
    }
    if ((originalBytes == 0) != (uniqueSymbols == 0)) {
        fail("empty-file size and unique-symbol count are inconsistent");
    }

    std::array<uint64_t, kSymbolCount> frequencies{};
    uint64_t frequencySum = 0;
    for (uint64_t i = 0; i < uniqueSymbols; ++i) {
        const int rawSymbol = input.get();
        if (rawSymbol == std::char_traits<char>::eof()) {
            fail("unexpected end of file while reading a frequency entry");
        }
        const uint8_t symbol = static_cast<uint8_t>(rawSymbol);
        const uint64_t frequency = readLittleEndian(input, 8, "symbol frequency");
        if (frequency == 0) {
            fail("frequency entries must be non-zero");
        }
        if (frequencies[symbol] != 0) {
            fail("frequency table contains a duplicate symbol");
        }
        if (frequency > std::numeric_limits<uint64_t>::max() - frequencySum) {
            fail("frequency total overflows the supported size");
        }
        frequencies[symbol] = frequency;
        frequencySum += frequency;
    }
    if (frequencySum != originalBytes) {
        fail("frequency table total does not equal the original size");
    }

    std::vector<std::unique_ptr<DecodeNode>> ownedNodes;
    ownedNodes.reserve(2 * kSymbolCount - 1);
    DecodeNode* root = buildDecodeTree(frequencies, ownedNodes);
    uint64_t encodedBits = 0;
    if (root != nullptr) {
        addEncodedBitCount(root, 0, encodedBits);
    }
    const uint64_t expectedPayloadBytes =
        encodedBits / 8 + (encodedBits % 8 == 0 ? 0 : 1);

    const std::streampos payloadStart = input.tellg();
    if (payloadStart == std::streampos(-1)) {
        fail("cannot determine where the bitstream begins");
    }
    const std::streamoff payloadOffset = static_cast<std::streamoff>(payloadStart);
    if (payloadOffset < 0 || static_cast<uint64_t>(payloadOffset) > compressedBytes) {
        fail("invalid .huff header length");
    }
    const uint64_t actualPayloadBytes = compressedBytes - static_cast<uint64_t>(payloadOffset);
    if (actualPayloadBytes != expectedPayloadBytes) {
        fail("bitstream byte count does not match the frequency table");
    }

    std::ofstream output(outputPath, std::ios::binary | std::ios::trunc);
    if (!output) {
        fail("cannot open output file: " + outputPath);
    }
    BufferedOutput bufferedOutput(output);
    BitReader bitReader(input, encodedBits, expectedPayloadBytes);
    std::array<uint64_t, kSymbolCount> decodedFrequencies{};

    auto emitSymbol = [&](uint8_t symbol) {
        if (decodedFrequencies[symbol] == std::numeric_limits<uint64_t>::max()) {
            fail("decoded symbol count overflows the supported size");
        }
        ++decodedFrequencies[symbol];
        bufferedOutput.writeByte(symbol);
    };

    if (originalBytes != 0) {
        if (root == nullptr) {
            fail("non-empty input has no Huffman tree");
        }

        if (root->isLeaf()) {
            for (uint64_t i = 0; i < originalBytes; ++i) {
                uint8_t bit = 0;
                bitReader.requireBit(bit);
                if (bit != 0) {
                    fail("single-symbol bitstream must contain only zero bits");
                }
                emitSymbol(static_cast<uint8_t>(root->symbol));
            }
        } else {
            DecodeNode* current = root;
            for (uint64_t i = 0; i < originalBytes; ++i) {
                while (!current->isLeaf()) {
                    uint8_t bit = 0;
                    bitReader.requireBit(bit);
                    current = bit == 0 ? current->left : current->right;
                    if (current == nullptr) {
                        fail("bitstream follows a missing Huffman-tree branch");
                    }
                }
                emitSymbol(static_cast<uint8_t>(current->symbol));
                current = root;
            }
        }
    }

    bitReader.finish();
    if (decodedFrequencies != frequencies) {
        fail("decoded byte counts do not match the stored frequency table");
    }

    bufferedOutput.flush();
    output.flush();
    if (!output) {
        fail("failed to flush decompressed output");
    }
    output.close();
    if (!output) {
        fail("failed to close decompressed output");
    }

    CompressionStats stats;
    stats.originalBytes = originalBytes;
    stats.compressedBytes = compressedBytes;
    stats.elapsedMs = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - startedAt).count();
    return stats;
}
