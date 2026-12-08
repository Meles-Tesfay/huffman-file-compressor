#ifndef FILE_PIPELINE_H
#define FILE_PIPELINE_H

#include <cstdint>
#include <string>

// Shared result type for the compression and decompression pipelines.
struct CompressionStats {
    uint64_t originalBytes = 0;
    uint64_t compressedBytes = 0;
    double elapsedMs = 0.0;
};

CompressionStats compressFile(const std::string& inputPath, const std::string& outputPath);

// Throws std::runtime_error if the input is unreadable, malformed, or cannot be decoded.
CompressionStats decompressFile(const std::string& inputPath, const std::string& outputPath);

#endif // FILE_PIPELINE_H
