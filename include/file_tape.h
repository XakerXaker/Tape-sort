#pragma once
#include "tape_interface.h"
#include "config.h"
#include <fstream>
#include <string>

class FileTape : public ITape {
public:
    FileTape(const std::string& filename, const TapeConfig& cfg);

    FileTape(const std::string& filename, const TapeConfig& cfg, size_t numElements);

    ~FileTape() override;

    int32_t read() override;
    void    write(int32_t value) override;
    bool    moveForward() override;
    bool    moveBackward() override;
    void    rewind() override;
    size_t  size() const override;
    size_t  pos()  const override;

    const std::string& filename() const { return filename_; }

private:
    void seekToPos();
    void applyDelay(uint32_t ms) const;

    std::fstream file_;
    std::string  filename_;
    TapeConfig   cfg_;
    size_t       size_     = 0;
    size_t       position_ = 0;
};
