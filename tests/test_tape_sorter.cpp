#include <gtest/gtest.h>
#include "file_tape.h"
#include "tape_sorter.h"
#include "config.h"

#include <algorithm>
#include <filesystem>
#include <numeric>
#include <random>
#include <vector>

namespace fs = std::filesystem;

static const TapeConfig kNoCfg{};

class TapeSorterTest : public ::testing::Test {
protected:
    std::string tmpDir_  = "tmp/sort_test";
    std::string inFile_  = "tmp/sort_in.tape";
    std::string outFile_ = "tmp/sort_out.tape";

    void SetUp() override {
        fs::create_directories(tmpDir_);
        fs::create_directories("tmp");
    }
    void TearDown() override {
        std::error_code ec;
        fs::remove(inFile_, ec);
        fs::remove(outFile_, ec);
        fs::remove_all(tmpDir_, ec);
    }

    void createInputTape(const std::vector<int32_t>& data) {
        FileTape tape(inFile_, kNoCfg, data.size());
        for (size_t i = 0; i < data.size(); ++i) {
            tape.write(data[i]);
            if (i + 1 < data.size()) tape.moveForward();
        }
    }

    std::vector<int32_t> readOutputTape(size_t n) {
        FileTape tape(outFile_, kNoCfg);
        std::vector<int32_t> result(n);
        for (size_t i = 0; i < n; ++i) {
            result[i] = tape.read();
            if (i + 1 < n) tape.moveForward();
        }
        return result;
    }
};

TEST_F(TapeSorterTest, AlreadySorted) {
    std::vector<int32_t> data = {1, 2, 3, 4, 5};
    createInputTape(data);

    FileTape inTape(inFile_, kNoCfg);
    FileTape outTape(outFile_, kNoCfg, data.size());

    TapeSorter sorter(1024, tmpDir_, kNoCfg);
    sorter.sort(inTape, outTape);

    auto result = readOutputTape(data.size());
    EXPECT_EQ(result, data);
}

TEST_F(TapeSorterTest, ReverseSorted) {
    std::vector<int32_t> data = {5, 4, 3, 2, 1};
    createInputTape(data);

    FileTape inTape(inFile_, kNoCfg);
    FileTape outTape(outFile_, kNoCfg, data.size());

    TapeSorter sorter(1024, tmpDir_, kNoCfg);
    sorter.sort(inTape, outTape);

    auto result = readOutputTape(data.size());
    std::vector<int32_t> expected = {1, 2, 3, 4, 5};
    EXPECT_EQ(result, expected);
}

TEST_F(TapeSorterTest, SingleElement) {
    std::vector<int32_t> data = {42};
    createInputTape(data);

    FileTape inTape(inFile_, kNoCfg);
    FileTape outTape(outFile_, kNoCfg, 1);

    TapeSorter sorter(64, tmpDir_, kNoCfg);
    sorter.sort(inTape, outTape);

    auto result = readOutputTape(1);
    EXPECT_EQ(result, data);
}

TEST_F(TapeSorterTest, WithDuplicates) {
    std::vector<int32_t> data = {3, 1, 4, 1, 5, 9, 2, 6, 5, 3, 5};
    createInputTape(data);

    FileTape inTape(inFile_, kNoCfg);
    FileTape outTape(outFile_, kNoCfg, data.size());

    TapeSorter sorter(20, tmpDir_, kNoCfg);
    sorter.sort(inTape, outTape);

    auto result = readOutputTape(data.size());
    auto expected = data;
    std::sort(expected.begin(), expected.end());
    EXPECT_EQ(result, expected);
}

TEST_F(TapeSorterTest, NegativeNumbers) {
    std::vector<int32_t> data = {-5, 3, -1, 0, 7, -10, 2};
    createInputTape(data);

    FileTape inTape(inFile_, kNoCfg);
    FileTape outTape(outFile_, kNoCfg, data.size());

    TapeSorter sorter(12, tmpDir_, kNoCfg);
    sorter.sort(inTape, outTape);

    auto result = readOutputTape(data.size());
    auto expected = data;
    std::sort(expected.begin(), expected.end());
    EXPECT_EQ(result, expected);
}

TEST_F(TapeSorterTest, MinimalMemory) {
    std::vector<int32_t> data = {9, 7, 5, 3, 1, 2, 4, 6, 8, 10};
    createInputTape(data);

    FileTape inTape(inFile_, kNoCfg);
    FileTape outTape(outFile_, kNoCfg, data.size());

    TapeSorter sorter(4, tmpDir_, kNoCfg);
    sorter.sort(inTape, outTape);

    auto result = readOutputTape(data.size());
    auto expected = data;
    std::sort(expected.begin(), expected.end());
    EXPECT_EQ(result, expected);
}

TEST_F(TapeSorterTest, RandomLarger) {
    const size_t N = 1000;
    std::mt19937 rng(42);
    std::uniform_int_distribution<int32_t> dist(-100000, 100000);

    std::vector<int32_t> data(N);
    for (auto& v : data) v = dist(rng);
    createInputTape(data);

    FileTape inTape(inFile_, kNoCfg);
    FileTape outTape(outFile_, kNoCfg, N);

    TapeSorter sorter(400, tmpDir_, kNoCfg);
    sorter.sort(inTape, outTape);

    auto result = readOutputTape(N);
    auto expected = data;
    std::sort(expected.begin(), expected.end());
    EXPECT_EQ(result, expected);
}
