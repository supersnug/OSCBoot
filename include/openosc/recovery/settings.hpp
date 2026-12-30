#pragma once
#include <array>
#include <cstdint>

namespace openosc {
enum class UpdateChoice : uint8_t { Ask, Always, Never };
enum UpdateOption { BootDelete, BootRestart, FirmwareDelete, FirmwareStart, UpdateOptionCount };
struct BootSettings {
    static constexpr uint8_t Durations[] = {0, 1, 2, 3, 5};
    uint8_t splashSeconds = 1;
    bool startInRecovery = false;
    bool detailedFault = false;
    std::array<UpdateChoice, UpdateOptionCount> afterUpdate{}; // Ask for every action.
    static constexpr unsigned FirstUpdateRow = 3, RowCount = FirstUpdateRow + UpdateOptionCount;

    // The caller owns the mounted volume. Missing or damaged copies use defaults;
    // an I/O error or unknown format prevents saving over settings we cannot read.
    bool load();
    bool save() const;
};
}
