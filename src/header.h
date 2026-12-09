#ifndef HEADER_H
#define HEADER_H

#include "huffman_tree.h"

#include <cstddef>
#include <cstdint>
#include <iosfwd>

inline constexpr char HUFF_MAGIC[4] = {'H', 'U', 'F', 'F'};
inline constexpr std::size_t HUFF_HEADER_FIXED_BYTES = 14;

struct HuffmanHeader {
    uint64_t originalSize = 0;
    uint16_t uniqueSymbols = 0;
    FrequencyTable frequencies{};
};

/**
 * Serializes the .huff binary header in little-endian order:
 * - Magic Number (4 bytes): "HUFF"
 * - Original Size (8 bytes, uint64_t LE)
 * - Unique Symbols (2 bytes, uint16_t LE, 0..256)
 * - Frequency Entries (9 * N bytes): N pairs of (uint8_t byte, uint64_t freq LE)
 *   for non-zero bytes in ascending byte order (0..255).
 *
 * Returns false on stream error or if sum(freqs) != originalSize.
 */
bool writeHeader(std::ostream& out, uint64_t originalSize, const FrequencyTable& freqs);

/**
 * Convenience overload accepting a HuffmanHeader struct.
 * Fails if header.uniqueSymbols is non-zero and disagrees with the non-zero
 * count in header.frequencies, or if writeHeader(out, originalSize, freqs) fails.
 */
bool writeHeader(std::ostream& out, const HuffmanHeader& header);

/**
 * Deserializes and validates a .huff binary header from an input stream.
 * On failure, resets outHeader to default values and returns false.
 */
bool readHeader(std::istream& in, HuffmanHeader& outHeader);

/**
 * Convenience overload populating outOriginalSize and outFreqs directly.
 * On failure, resets outOriginalSize to 0 and clears outFreqs.
 */
bool readHeader(std::istream& in, uint64_t& outOriginalSize, FrequencyTable& outFreqs);

#endif // HEADER_H
