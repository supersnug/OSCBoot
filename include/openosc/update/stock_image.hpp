#pragma once
#include "openosc/update/layout.hpp"
#include <algorithm>
#include <cstring>

namespace openosc::stock {
#ifndef OPENOSC_GD32H737
// Recognize the layout and model-specific factory updater, not a specific build.
// Input is the complete, size-checked factory block. This is not a signature.
inline bool compatible(const uint8_t* block) {
    constexpr unsigned slots = 171;
    constexpr unsigned codeBytes = layout::CalibrationBase - layout::FactoryBase;
    uint32_t vectors[slots];
    std::memcpy(vectors, block, sizeof vectors);
    if (vectors[0] <= 0x20000000 || vectors[0] > 0x20020000 || (vectors[0] & 7)) return false;
    for (unsigned i = 1; i < slots; ++i) {
        const auto address = vectors[i];
        if ((i >= 7 && i <= 10) || i == 13) {
            if (address) return false;
            continue;
        }
        if (i >= 16 && !address) continue;
        if (!(address & 1) || (address & ~1u) < layout::FactoryBase + sizeof vectors ||
            address >= layout::CalibrationBase) return false;
    }
    const auto* end = block + codeBytes;
    const auto contains = [&](const char* marker) {
        return std::search(block + sizeof vectors, end, marker, marker + std::strlen(marker) + 1) != end;
    };
    return contains(".ZTK") && (contains("0:firmware") || contains("1:firmware")) &&
        contains(OPENOSC_BOARD == 706 ? "update_gen_706" : "update_gen_703");
}
#endif
}
