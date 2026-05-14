#pragma once
#include <cstdint>
#include <cstddef>

class ITape {
public:
    virtual ~ITape() = default;

    virtual int32_t read() = 0;

    virtual void write(int32_t value) = 0;

    virtual bool moveForward() = 0;

    virtual bool moveBackward() = 0;

    virtual void rewind() = 0;

    virtual size_t size() const = 0;

    virtual size_t pos() const = 0;
};
