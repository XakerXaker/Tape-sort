#include <gtest/gtest.h>
#include "file_tape.h"
#include "config.h"

#include <filesystem>
#include <fstream>
#include <vector>
#include <cstdio>

namespace fs = std::filesystem;

static const TapeConfig kNoCfg{};

class FileTapeTest : public ::testing::Test {
protected:
    std::string testFile_ = "tmp/test_tape.tape";

    void SetUp() override {
        fs::create_directories("tmp");
    }
    void TearDown() override {
        std::error_code ec;
        fs::remove(testFile_, ec);
    }
};

TEST_F(FileTapeTest, WriteAndRead) {
    {
        FileTape tape(testFile_, kNoCfg, 5);
        for (int32_t i = 0; i < 5; ++i) {
            tape.write(i * 10);
            if (i < 4) tape.moveForward();
        }
    }
    {
        FileTape tape(testFile_, kNoCfg);
        EXPECT_EQ(tape.size(), 5u);
        for (int32_t i = 0; i < 5; ++i) {
            EXPECT_EQ(tape.read(), i * 10);
            if (i < 4) EXPECT_TRUE(tape.moveForward());
        }
    }
}

TEST_F(FileTapeTest, Rewind) {
    FileTape tape(testFile_, kNoCfg, 3);
    tape.write(1); tape.moveForward();
    tape.write(2); tape.moveForward();
    tape.write(3);

    tape.rewind();
    EXPECT_EQ(tape.pos(), 0u);
    EXPECT_EQ(tape.read(), 1);
}

TEST_F(FileTapeTest, MoveBackward) {
    FileTape tape(testFile_, kNoCfg, 3);
    tape.write(10); tape.moveForward();
    tape.write(20); tape.moveForward();
    tape.write(30);

    EXPECT_TRUE(tape.moveBackward());
    EXPECT_EQ(tape.pos(), 1u);
    EXPECT_EQ(tape.read(), 20);

    EXPECT_TRUE(tape.moveBackward());
    EXPECT_EQ(tape.pos(), 0u);
    EXPECT_EQ(tape.read(), 10);

    EXPECT_FALSE(tape.moveBackward());
}

TEST_F(FileTapeTest, MoveForwardAtEnd) {
    FileTape tape(testFile_, kNoCfg, 2);
    tape.write(1); tape.moveForward();
    tape.write(2);
    EXPECT_FALSE(tape.moveForward());
}

TEST_F(FileTapeTest, SingleElement) {
    FileTape tape(testFile_, kNoCfg, 1);
    tape.write(42);
    EXPECT_EQ(tape.read(), 42);
    EXPECT_FALSE(tape.moveForward());
    EXPECT_FALSE(tape.moveBackward());
}

TEST_F(FileTapeTest, Overwrite) {
    FileTape tape(testFile_, kNoCfg, 3);
    tape.write(1); tape.moveForward();
    tape.write(2); tape.moveForward();
    tape.write(3);

    tape.rewind();
    tape.moveForward();
    tape.write(99);

    tape.rewind();
    EXPECT_EQ(tape.read(), 1);   tape.moveForward();
    EXPECT_EQ(tape.read(), 99);  tape.moveForward();
    EXPECT_EQ(tape.read(), 3);
}

TEST(ConfigTest, LoadFromFile) {
    const std::string path = "tmp/test_config.cfg";
    {
        std::ofstream f(path);
        f << "# comment\n"
          << "read_delay_ms=5\n"
          << "write_delay_ms = 10\n"
          << "rewind_delay_ms=15\n"
          << "shift_delay_ms=20\n";
    }
    TapeConfig cfg = TapeConfig::loadFromFile(path);
    EXPECT_EQ(cfg.readDelayMs,   5u);
    EXPECT_EQ(cfg.writeDelayMs,  10u);
    EXPECT_EQ(cfg.rewindDelayMs, 15u);
    EXPECT_EQ(cfg.shiftDelayMs,  20u);

    std::error_code ec;
    fs::remove(path, ec);
}

TEST(ConfigTest, MissingFileUsesDefaults) {
    TapeConfig cfg = TapeConfig::loadFromFile("nonexistent_file.cfg");
    EXPECT_EQ(cfg.readDelayMs,   0u);
    EXPECT_EQ(cfg.writeDelayMs,  0u);
    EXPECT_EQ(cfg.rewindDelayMs, 0u);
    EXPECT_EQ(cfg.shiftDelayMs,  0u);
}
