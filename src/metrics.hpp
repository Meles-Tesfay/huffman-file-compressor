#ifndef METRICS_HPP
#define METRICS_HPP

#include <cstdint>

struct CompressionStats {
    uint64_t originalBytes = 0;
    uint64_t compressedBytes = 0;
    double elapsedMs = 0.0;
};

double calculateCompressionRatio(
    uint64_t originalBytes,
    uint64_t compressedBytes
);

double calculateSpaceSaved(
    uint64_t originalBytes,
    uint64_t compressedBytes
);

void displayCompressionStats(const CompressionStats& stats);

#endif