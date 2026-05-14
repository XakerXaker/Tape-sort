#include "file_tape.h"
#include <stdexcept>
#include <thread>
#include <chrono>
#include <vector>
#include <filesystem>

void FileTape::seekToPos() {
    file_.seekg(static_cast<std::streamoff>(position_ * sizeof(int32_t)),
                std::ios::beg);
    file_.seekp(static_cast<std::streamoff>(position_ * sizeof(int32_t)),
                std::ios::beg);
}

void FileTape::applyDelay(uint32_t ms) const {
    if (ms > 0)
        std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

FileTape::FileTape(const std::string& filename, const TapeConfig& cfg)
    : filename_(filename), cfg_(cfg)
{
    namespace fs = std::filesystem;
    if (!fs::exists(filename))
        throw std::runtime_error("FileTape: file not found: " + filename);

    auto fileSize = fs::file_size(filename);
    size_ = static_cast<size_t>(fileSize / sizeof(int32_t));

    file_.open(filename, std::ios::in | std::ios::out | std::ios::binary);
    if (!file_.is_open())
        throw std::runtime_error("FileTape: cannot open " + filename);
}

FileTape::FileTape(const std::string& filename, const TapeConfig& cfg,
                   size_t numElements)
    : filename_(filename), cfg_(cfg), size_(numElements)
{
    namespace fs = std::filesystem;
    auto parent = fs::path(filename).parent_path();
    if (!parent.empty()) fs::create_directories(parent);

    {
        std::ofstream out(filename, std::ios::binary | std::ios::trunc);
        if (!out.is_open())
            throw std::runtime_error("FileTape: cannot create " + filename);
        std::vector<int32_t> zeros(numElements, 0);
        out.write(reinterpret_cast<const char*>(zeros.data()),
                  static_cast<std::streamsize>(numElements * sizeof(int32_t)));
    }

    file_.open(filename, std::ios::in | std::ios::out | std::ios::binary);
    if (!file_.is_open())
        throw std::runtime_error("FileTape: cannot reopen " + filename);
}

FileTape::~FileTape() {
    if (file_.is_open()) file_.close();
}

int32_t FileTape::read() {
    applyDelay(cfg_.readDelayMs);
    seekToPos();
    int32_t val = 0;
    file_.read(reinterpret_cast<char*>(&val), sizeof(val));
    if (!file_)
        throw std::runtime_error("FileTape::read failed at pos " +
                                 std::to_string(position_));
    return val;
}

void FileTape::write(int32_t value) {
    applyDelay(cfg_.writeDelayMs);
    seekToPos();
    file_.write(reinterpret_cast<const char*>(&value), sizeof(value));
    file_.flush();
    if (!file_)
        throw std::runtime_error("FileTape::write failed at pos " +
                                 std::to_string(position_));
}

bool FileTape::moveForward() {
    if (position_ + 1 >= size_) return false;
    applyDelay(cfg_.shiftDelayMs);
    ++position_;
    return true;
}

bool FileTape::moveBackward() {
    if (position_ == 0) return false;
    applyDelay(cfg_.shiftDelayMs);
    --position_;
    return true;
}

void FileTape::rewind() {
    applyDelay(cfg_.rewindDelayMs);
    position_ = 0;
}

size_t FileTape::size() const { return size_; }
size_t FileTape::pos()  const { return position_; }
