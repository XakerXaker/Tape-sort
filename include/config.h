#pragma once
#include <cstdint>
#include <string>


struct TapeConfig {
    uint32_t readDelayMs   = 0;
    uint32_t writeDelayMs  = 0;
    uint32_t rewindDelayMs = 0;
    uint32_t shiftDelayMs  = 0;

    static TapeConfig loadFromFile(const std::string& path);
};
