#include <iostream>
#include <string>
#include <stdexcept>
#include <chrono>

#include "metrics.hpp"

// Provided by Member 4 and Member 5
CompressionStats compressFile(
    const std::string& inputPath,
    const std::string& outputPath
);

CompressionStats decompressFile(
    const std::string& inputPath,
    const std::string& outputPath
);

void showUsage() {

    std::cout << "\nHuffman File Compressor\n\n";

    std::cout << "Usage:\n";

    std::cout << "  compressor compress <input> <output>\n";

    std::cout << "  compressor decompress <input> <output>\n";

    std::cout << "  compressor help\n\n";
}

int main(int argc, char* argv[]) {

    try {

        if (argc == 2 &&
            std::string(argv[1]) == "help") {

            showUsage();
            return 0;
        }

        if (argc != 4) {

            std::cerr << "Error: Invalid arguments!\n";

            showUsage();

            return 1;
        }

        std::string command = argv[1];
        std::string inputPath = argv[2];
        std::string outputPath = argv[3];

        if (inputPath == outputPath) {
            throw std::runtime_error(
                "Input and output paths must be different!"
            );
        }

        CompressionStats stats;

        if (command == "compress") {

            std::cout << "Compressing file...\n";

            stats = compressFile(inputPath, outputPath);

            std::cout << "Compression completed!\n";

            displayCompressionStats(stats);
        }

        else if (command == "decompress") {

            std::cout << "Decompressing file...\n";

            stats = decompressFile(inputPath, outputPath);

            std::cout << "Decompression completed!\n";

            std::cout << "\nOriginal size: "
                      << stats.originalBytes << " bytes\n";

            std::cout << "Output size: "
                      << stats.compressedBytes << " bytes\n";

            std::cout << "Elapsed time: "
                      << stats.elapsedMs << " ms\n";
        }

        else {

            std::cerr << "Error: Unknown command!\n";

            showUsage();

            return 1;
        }

    }

    catch (const std::exception& e) {

        std::cerr << "Error: " << e.what() << '\n';

        return 1;
    }

    return 0;
}