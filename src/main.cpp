#include "config.h"
#include "file_tape.h"
#include "tape_sorter.h"

#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include <filesystem>

static size_t textToBinary(const std::string& textFile,
                           const std::string& binFile) {
    std::ifstream in(textFile);
    if (!in.is_open())
        throw std::runtime_error("Cannot open input file: " + textFile);

    std::vector<int32_t> data;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        data.push_back(static_cast<int32_t>(std::stol(line)));
    }

    std::ofstream out(binFile, std::ios::binary | std::ios::trunc);
    if (!out.is_open())
        throw std::runtime_error("Cannot create binary tape: " + binFile);
    out.write(reinterpret_cast<const char*>(data.data()),
              static_cast<std::streamsize>(data.size() * sizeof(int32_t)));
    return data.size();
}

static void binaryToText(const std::string& binFile,
                          const std::string& textFile,
                          size_t n) {
    std::ifstream in(binFile, std::ios::binary);
    if (!in.is_open())
        throw std::runtime_error("Cannot open binary tape: " + binFile);

    std::ofstream out(textFile);
    if (!out.is_open())
        throw std::runtime_error("Cannot create output file: " + textFile);

    for (size_t i = 0; i < n; ++i) {
        int32_t val;
        in.read(reinterpret_cast<char*>(&val), sizeof(val));
        out << val << "\n";
    }
}

static void printUsage(const char* prog) {
    std::cerr
        << "Usage:\n"
        << "  " << prog << " <input.txt> <output.txt> "
           "[-m <memory_bytes>] [-c <config_file>]\n\n"
        << "  input.txt   – text file, one integer per line\n"
        << "  output.txt  – sorted output (text, one integer per line)\n"
        << "  -m N        – RAM limit in bytes (default: 67108864 = 64 MB)\n"
        << "  -c file     – tape config file   (default: config.cfg)\n";
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        printUsage(argv[0]);
        return 1;
    }

    std::string inputFile  = argv[1];
    std::string outputFile = argv[2];
    size_t memLimit        = 64 * 1024 * 1024;
    std::string cfgFile    = "config.cfg";
    std::string tmpDir     = "tmp";

    for (int i = 3; i < argc; ++i) {
        if (std::strcmp(argv[i], "-m") == 0 && i + 1 < argc) {
            memLimit = std::stoull(argv[++i]);
        } else if (std::strcmp(argv[i], "-c") == 0 && i + 1 < argc) {
            cfgFile = argv[++i];
        }
    }

    TapeConfig cfg = TapeConfig::loadFromFile(cfgFile);
    std::cerr << "[main] Delays: read=" << cfg.readDelayMs
              << " ms, write=" << cfg.writeDelayMs
              << " ms, shift=" << cfg.shiftDelayMs
              << " ms, rewind=" << cfg.rewindDelayMs << " ms\n";
    std::cerr << "[main] Memory limit: " << memLimit << " bytes\n";

    std::string binInput  = tmpDir + "/input.tape";
    std::string binOutput = tmpDir + "/output.tape";

    std::filesystem::create_directories(tmpDir);
    size_t N = textToBinary(inputFile, binInput);
    std::cerr << "[main] Input: " << N << " elements.\n";

    if (N == 0) {
        std::ofstream(outputFile);
        std::cerr << "[main] Empty input — nothing to sort.\n";
        return 0;
    }

    FileTape inTape(binInput, cfg);
    FileTape outTape(binOutput, cfg, N);

    TapeSorter sorter(memLimit, tmpDir, cfg);
    sorter.sort(inTape, outTape);

    binaryToText(binOutput, outputFile, N);

    std::error_code ec;
    std::filesystem::remove(binInput, ec);
    std::filesystem::remove(binOutput, ec);

    std::cerr << "[main] Output written to " << outputFile << "\n";
    return 0;
}
