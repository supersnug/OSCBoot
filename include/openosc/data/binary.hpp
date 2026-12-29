#pragma once
#include <cstdint>

namespace openosc {
class Binary {
public:
    static uint64_t readLe(const uint8_t *data, unsigned bytes) {
        uint64_t value = 0;
        for (unsigned i = 0; i < bytes; ++i)
            value |= uint64_t(data[i]) << (i * 8);
        return value;
    }
};
} // namespace openosc
