#include "frequency.hpp"
#include <fstream>
#include <stdexcept>

FrequencyTable calculateFrequencies(
    const std::string& inputPath,
    uint64_t& outFileSize
) {
    FrequencyTable frequencies{};
    outFileSize = 0;

    // Open file in binary mode
    std::ifstream input(inputPath, std::ios::binary);

    if (!input) {
        throw std::runtime_error("Cannot open input file!");
    }

    // Read file in chunks of 4096 bytes
    const size_t BUFFER_SIZE = 4096;
    char buffer[BUFFER_SIZE];

    while (input.read(buffer, BUFFER_SIZE) || input.gcount() > 0) {

        std::streamsize bytesRead = input.gcount();

        for (std::streamsize i = 0; i < bytesRead; i++) {

            unsigned char byte =
                static_cast<unsigned char>(buffer[i]);

            frequencies[byte]++;
            outFileSize++;
        }
    }

    return frequencies;
}