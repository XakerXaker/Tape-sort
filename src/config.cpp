#include "config.h"
#include <fstream>
#include <iostream>
#include <algorithm>
#include <limits>
#include <stdexcept>

TapeConfig TapeConfig::loadFromFile(const std::string& path) {
    TapeConfig cfg;
    std::ifstream in(path);
    if (!in.is_open()) {
        std::cerr << "[config] Cannot open " << path
                  << ", using default delays (0 ms).\n";
        return cfg;
    }

    std::string line;
    while (std::getline(in, line)) {
        line.erase(std::remove_if(line.begin(), line.end(), ::isspace),
                   line.end());
        if (line.empty() || line[0] == '#') continue;

        auto eq = line.find('=');
        if (eq == std::string::npos) continue;

        std::string key   = line.substr(0, eq);
        unsigned long raw = std::stoul(line.substr(eq + 1));

        if (raw > std::numeric_limits<uint32_t>::max())
            throw std::out_of_range("Config value too large for key: " + key);

        uint32_t val = static_cast<uint32_t>(raw);

        if      (key == "read_delay_ms")   cfg.readDelayMs   = val;
        else if (key == "write_delay_ms")  cfg.writeDelayMs  = val;
        else if (key == "rewind_delay_ms") cfg.rewindDelayMs = val;
        else if (key == "shift_delay_ms")  cfg.shiftDelayMs  = val;
    }
    return cfg;
}
