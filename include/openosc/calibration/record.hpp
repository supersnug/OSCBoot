#pragma once
#include <cstdint>
#include "openosc/calibration/data.hpp"

namespace openosc {
// Read-only access to the raw factory words and their automatically detected format.
class CalibrationRecord {
public:
    static constexpr unsigned Channels = 2, Rows = 12, Columns = 7;
    static constexpr unsigned RecordBytes = CalibrationData::RecordBytes;
    uint16_t value(unsigned channel, unsigned row, unsigned column) const;
    uint16_t word(unsigned offset) const;
    bool load(CalibrationData& output) const;
};
}
