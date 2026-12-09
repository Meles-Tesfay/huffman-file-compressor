#include "metrics.hpp"

#include <iostream>
#include <iomanip>

double calculateCompressionRatio(
    uint64_t originalBytes,
    uint64_t compressedBytes
) {
    if (compressedBytes == 0) {
        return 0.0;
    }

    return static_cast<double>(originalBytes)
           / compressedBytes;
}

double calculateSpaceSaved(
    uint64_t originalBytes,
    uint64_t compressedBytes
) {
    if (originalBytes == 0) {
        return 0.0;
    }

    double saved =
        (static_cast<double>(originalBytes) - compressedBytes)
        / originalBytes * 100.0;

    return saved;
}

void displayCompressionStats(const CompressionStats& stats) {

    std::cout << "\n========== COMPRESSION REPORT ==========\n";

    std::cout << "Original size: "
              << stats.originalBytes << " bytes\n";

    std::cout << "Compressed size: "
              << stats.compressedBytes << " bytes\n";

    std::cout << std::fixed << std::setprecision(2);

    std::cout << "Compression ratio: "
              << calculateCompressionRatio(
                     stats.originalBytes,
                     stats.compressedBytes
                 ) << ":1\n";

    std::cout << "Space saved: "
              << calculateSpaceSaved(
                     stats.originalBytes,
                     stats.compressedBytes
                 ) << "%\n";

    std::cout << "Elapsed time: "
              << stats.elapsedMs << " ms\n";

    std::cout << "========================================\n";
}