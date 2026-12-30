#pragma once
#include "openosc/recovery/settings.hpp"

namespace openosc::settings_format {
constexpr uint8_t CurrentVersion = 1;

// On-disk envelope. Keep its size, version byte and CRC location stable.
struct Record {
    char magic[4];
    uint32_t generation;
    uint8_t version, splash, recovery, detailed;
    std::array<UpdateChoice, 4> afterUpdate;
    uint32_t crc;
};
static_assert(sizeof(Record) == 20);

// Called with a CRC-checked record. False protects unsupported data from overwrite.
bool decode(const Record& record, BootSettings& settings);
}
