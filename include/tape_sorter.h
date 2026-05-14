#pragma once
#include "tape_interface.h"
#include "config.h"
#include <string>

class TapeSorter {
public:
    TapeSorter(size_t memoryLimitBytes,
               const std::string& tmpDir,
               const TapeConfig& cfg);

    void sort(ITape& input, ITape& output);

private:
    size_t      memLimit_;
    std::string tmpDir_;
    TapeConfig  cfg_;
};
