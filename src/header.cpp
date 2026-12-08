#include "header.h"

#include <array>
#include <cstring>
#include <istream>
#include <limits>
#include <ostream>

namespace {

void writeUint16LE(std::ostream& out, uint16_t value) {
    const char buf[2] = {
        static_cast<char>(value & 0xFFu),
        static_cast<char>((value >> 8) & 0xFFu),
    };
    out.write(buf, 2);
}

void writeUint64LE(std::ostream& out, uint64_t value) {
    char buf[8];
    for (int i = 0; i < 8; ++i) {
        buf[i] = static_cast<char>((value >> (8 * i)) & 0xFFu);
    }
    out.write(buf, 8);
}

bool readUint16LE(std::istream& in, uint16_t& outValue) {
    uint8_t buf[2];
    if (!in.read(reinterpret_cast<char*>(buf), 2)) {
        return false;
    }
    outValue = static_cast<uint16_t>(buf[0]) |
               (static_cast<uint16_t>(buf[1]) << 8);
    return true;
}

bool readUint64LE(std::istream& in, uint64_t& outValue) {
    uint8_t buf[8];
    if (!in.read(reinterpret_cast<char*>(buf), 8)) {
        return false;
    }
    outValue = 0;
    for (int i = 0; i < 8; ++i) {
        outValue |= static_cast<uint64_t>(buf[i]) << (8 * i);
    }
    return true;
}

uint16_t countUniqueAndSum(const FrequencyTable& freqs, uint64_t& outTotal, bool& outOverflow) {
    uint16_t uniqueCount = 0;
    outTotal = 0;
    outOverflow = false;

    for (int i = 0; i < 256; ++i) {
        if (freqs[i] > 0) {
            ++uniqueCount;
            if (freqs[i] > std::numeric_limits<uint64_t>::max() - outTotal) {
                outOverflow = true;
                return uniqueCount;
            }
            outTotal += freqs[i];
        }
    }
    return uniqueCount;
}

} // namespace

bool writeHeader(std::ostream& out, uint64_t originalSize, const FrequencyTable& freqs) {
    if (!out) {
        return false;
    }

    uint64_t totalFreq = 0;
    bool overflow = false;
    const uint16_t uniqueSymbols = countUniqueAndSum(freqs, totalFreq, overflow);
    if (overflow || totalFreq != originalSize) {
        return false;
    }

    out.write(HUFF_MAGIC, sizeof(HUFF_MAGIC));
    writeUint64LE(out, originalSize);
    writeUint16LE(out, uniqueSymbols);

    for (int i = 0; i < 256; ++i) {
        if (freqs[i] > 0) {
            const char byteChar = static_cast<char>(static_cast<uint8_t>(i));
            out.write(&byteChar, 1);
            writeUint64LE(out, freqs[i]);
        }
    }

    return static_cast<bool>(out);
}

bool writeHeader(std::ostream& out, const HuffmanHeader& header) {
    uint64_t totalFreq = 0;
    bool overflow = false;
    const uint16_t uniqueSymbols = countUniqueAndSum(header.frequencies, totalFreq, overflow);
    if (overflow) {
        return false;
    }
    if (header.uniqueSymbols != 0 && header.uniqueSymbols != uniqueSymbols) {
        return false;
    }
    return writeHeader(out, header.originalSize, header.frequencies);
}

bool readHeader(std::istream& in, HuffmanHeader& outHeader) {
    outHeader = HuffmanHeader{};
    if (!in) {
        return false;
    }

    char magic[4];
    if (!in.read(magic, sizeof(magic))) {
        return false;
    }
    if (std::memcmp(magic, HUFF_MAGIC, sizeof(HUFF_MAGIC)) != 0) {
        return false;
    }

    uint64_t originalSize = 0;
    uint16_t uniqueSymbols = 0;
    if (!readUint64LE(in, originalSize) || !readUint16LE(in, uniqueSymbols)) {
        return false;
    }
    if (uniqueSymbols > 256) {
        return false;
    }

    std::array<bool, 256> seen{};
    FrequencyTable freqs{};
    uint64_t totalFreq = 0;

    for (uint16_t i = 0; i < uniqueSymbols; ++i) {
        uint8_t byteVal = 0;
        uint64_t freqVal = 0;
        if (!in.read(reinterpret_cast<char*>(&byteVal), 1) || !readUint64LE(in, freqVal)) {
            return false;
        }
        if (freqVal == 0 || seen[byteVal]) {
            return false;
        }
        if (freqVal > std::numeric_limits<uint64_t>::max() - totalFreq) {
            return false;
        }
        seen[byteVal] = true;
        freqs[byteVal] = freqVal;
        totalFreq += freqVal;
    }

    if (totalFreq != originalSize) {
        return false;
    }

    outHeader.originalSize = originalSize;
    outHeader.uniqueSymbols = uniqueSymbols;
    outHeader.frequencies = freqs;
    return true;
}

bool readHeader(std::istream& in, uint64_t& outOriginalSize, FrequencyTable& outFreqs) {
    HuffmanHeader header;
    if (!readHeader(in, header)) {
        outOriginalSize = 0;
        outFreqs.fill(0);
        return false;
    }
    outOriginalSize = header.originalSize;
    outFreqs = header.frequencies;
    return true;
}
