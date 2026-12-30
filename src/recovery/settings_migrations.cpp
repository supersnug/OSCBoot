#include "settings_format.hpp"

namespace openosc::settings_format {
// Version 1 is the 0.3.0 baseline. When changing the on-disk format:
// - Bump CurrentVersion and update the writer. Dispatch here on the record version,
//   not the firmware version: users can skip releases. Retain each released decoder.
// - Decode into today's defaults, mapping only fields the old format defined.
//   Do not write during migration; save() rotates slots on the next settings save.
// - Test a saved record from each supported format, including a direct upgrade
//   to the latest, and verify that unsupported newer records are never overwritten.
// Temporary migrations for local builds must not be pushed.
bool decode(const Record& record, BootSettings& settings) {
    if (record.version != 1) return false;
    settings = BootSettings{};
    for (auto seconds : BootSettings::Durations)
        if (seconds == record.splash) settings.splashSeconds = seconds;
    settings.startInRecovery = record.recovery == 1;
    settings.detailedFault = record.detailed == 1;
    for (unsigned i = 0; i < record.afterUpdate.size(); ++i)
        if (record.afterUpdate[i] <= UpdateChoice::Never) settings.afterUpdate[i] = record.afterUpdate[i];
    return true;
}
}
