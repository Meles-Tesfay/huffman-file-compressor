#ifndef FREQUENCY_HPP
#define FREQUENCY_HPP

#include <array>
#include <cstdint>
#include <string>

using FrequencyTable = std::array<uint64_t, 256>;

FrequencyTable calculateFrequencies(
    const std::string& inputPath,
    uint64_t& outFileSize
);

#endif