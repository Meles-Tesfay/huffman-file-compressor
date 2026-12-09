#include <array>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>

using FrequencyTable = std::array<uint64_t, 256>;
using CodeTable = std::array<std::string, 256>;

struct HuffmanNode {
    uint8_t byte = 0;
    uint64_t freq = 0;
    HuffmanNode* left = nullptr;
    HuffmanNode* right = nullptr;
    bool isLeaf() const { return !left && !right; }
};

FrequencyTable calculateFrequencies(const std::string& inputPath,
                                     uint64_t& outFileSize);
HuffmanNode* buildHuffmanTree(const FrequencyTable& freqs);
void freeHuffmanTree(HuffmanNode* root);
CodeTable generateCodes(const HuffmanNode* root);

class BitWriter {
public:
    explicit BitWriter(std::ostream& out);
    void writeBit(uint8_t bit);
    void writeBits(const std::string& bits);
    void flush();
};

struct CompressionStats {
    uint64_t originalBytes = 0;
    uint64_t compressedBytes = 0;
    double elapsedMs = 0.0;
};

static void writeUint16LE(std::ostream& out, uint16_t value) {
    for (unsigned int i = 0; i < 2; ++i)
        out.put(static_cast<char>((value >> (8 * i)) & 0xFF));
}

static void writeUint64LE(std::ostream& out, uint64_t value) {
    for (unsigned int i = 0; i < 8; ++i)
        out.put(static_cast<char>((value >> (8 * i)) & 0xFF));
}

// Format: "HUFF" + original size + unique-symbol count +
// ascending (byte, frequency) entries.
static void writeHeader(std::ostream& out, uint64_t originalSize,
                        const FrequencyTable& freqs) {
    out.write("HUFF", 4);
    writeUint64LE(out, originalSize);

    uint16_t uniqueSymbols = 0;
    for (uint64_t f : freqs)
        if (f != 0) ++uniqueSymbols;

    writeUint16LE(out, uniqueSymbols);

    for (std::size_t symbol = 0; symbol < freqs.size(); ++symbol) {
        if (freqs[symbol] == 0) continue;
        out.put(static_cast<char>(static_cast<uint8_t>(symbol)));
        writeUint64LE(out, freqs[symbol]);
    }

    if (!out)
        throw std::runtime_error("Failed while writing Huffman header.");
}

CompressionStats compressFile(const std::string& inputPath,
                               const std::string& outputPath) {
    const auto start = std::chrono::steady_clock::now();
    CompressionStats stats{};

    // Pass 1: count every byte and determine the original size.
    uint64_t originalSize = 0;
    const FrequencyTable freqs =
        calculateFrequencies(inputPath, originalSize);
    stats.originalBytes = originalSize;

    std::ofstream output(outputPath, std::ios::binary);
    if (!output)
        throw std::runtime_error("Cannot open output file: " + outputPath);

    writeHeader(output, originalSize, freqs);

    // Empty input has a valid header and no bitstream.
    if (originalSize == 0) {
        output.close();
        if (!output)
            throw std::runtime_error("Failed to finish empty output file.");

        std::ifstream sizeCheck(outputPath, std::ios::binary | std::ios::ate);
        if (!sizeCheck)
            throw std::runtime_error("Cannot determine compressed file size.");
        stats.compressedBytes =
            static_cast<uint64_t>(sizeCheck.tellg());

        stats.elapsedMs = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - start).count();
        return stats;
    }

    HuffmanNode* root = buildHuffmanTree(freqs);
    if (!root)
        throw std::runtime_error("Huffman tree construction returned null.");

    try {
        const CodeTable codes = generateCodes(root);

        // Pass 2: stream the input; do not keep the entire bitstream in RAM.
        std::ifstream input(inputPath, std::ios::binary);
        if (!input)
            throw std::runtime_error("Cannot reopen input file: " + inputPath);

        BitWriter bitWriter(output);
        char rawByte;
        uint64_t bytesRead = 0;

        while (input.get(rawByte)) {
            const uint8_t symbol =
                static_cast<uint8_t>(static_cast<unsigned char>(rawByte));
            const std::string& code = codes[symbol];

            if (code.empty())
                throw std::runtime_error("Missing Huffman code for input byte.");

            bitWriter.writeBits(code);
            ++bytesRead;
        }

        if (!input.eof())
            throw std::runtime_error("Error reading input file.");

        if (bytesRead != originalSize)
            throw std::runtime_error(
                "Input changed between frequency counting and encoding.");

        // BitWriter is responsible for MSB-first packing and zero padding.
        bitWriter.flush();

        input.close();
        output.close();
        if (!output)
            throw std::runtime_error("Failed while writing compressed file.");
    } catch (...) {
        freeHuffmanTree(root);
        throw;
    }

    freeHuffmanTree(root);

    std::ifstream sizeCheck(outputPath, std::ios::binary | std::ios::ate);
    if (!sizeCheck)
        throw std::runtime_error("Cannot determine compressed file size.");
    const std::streampos endPos = sizeCheck.tellg();
    if (endPos < 0)
        throw std::runtime_error("Cannot determine compressed file size.");
    stats.compressedBytes = static_cast<uint64_t>(endPos);

    stats.elapsedMs = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - start).count();
    return stats;
}s