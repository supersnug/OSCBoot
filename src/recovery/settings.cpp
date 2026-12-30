#include "settings_format.hpp"
#include "openosc/update/crc32.hpp"
#include "ff.h"
#include <cstddef>
#include <cstring>

namespace openosc {
namespace {
constexpr const char* Paths[] = {"/oscboot/SETTINGS/PREFS0.DAT", "/oscboot/SETTINGS/PREFS1.DAT"};
using settings_format::Record;
struct Latest {
    BootSettings settings;
    uint32_t generation = 0;
    int slot = -1;
};
bool readCopies(Latest& latest) {
    for (int slot = 0; slot < 2; ++slot) {
        FIL file{};
        const auto opened = f_open(&file, Paths[slot], FA_READ);
        if (opened == FR_NO_FILE || opened == FR_NO_PATH) continue;
        if (opened != FR_OK) return false;
        Record r{};
        UINT bytes = 0;
        const auto length = f_size(&file);
        const auto result = f_read(&file, &r, sizeof r, &bytes);
        if (f_close(&file) != FR_OK || result != FR_OK) return false;
        if (bytes != sizeof r || std::memcmp(r.magic, "OSBP", 4)) continue;
        if (length != sizeof r || r.crc != Crc32::compute(&r, offsetof(Record, crc))) continue;
        if (r.version == 0) continue;
        BootSettings decoded;
        if (!settings_format::decode(r, decoded)) return false;
        if (latest.slot < 0 || int32_t(r.generation - latest.generation) > 0)
            latest = {decoded, r.generation, slot};
    }
    return true;
}
}
bool BootSettings::load() {
    Latest latest;
    if (!readCopies(latest)) return false;
    *this = latest.settings;
    return true;
}
bool BootSettings::save() const {
    Latest latest;
    if (!readCopies(latest)) return false;
    Record r{{'O','S','B','P'}, latest.generation + 1, settings_format::CurrentVersion, splashSeconds,
             uint8_t(startInRecovery), uint8_t(detailedFault), afterUpdate, 0};
    r.crc = Crc32::compute(&r, offsetof(Record, crc));
    FIL file{};
    if (f_open(&file, Paths[latest.slot == 0 ? 1 : 0], FA_WRITE | FA_CREATE_ALWAYS) != FR_OK) return false;
    UINT written = 0;
    const auto result = f_write(&file, &r, sizeof r, &written);
    return f_close(&file) == FR_OK && result == FR_OK && written == sizeof r;
}
}
