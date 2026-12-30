#pragma once

namespace openosc::storage {
// Application and bootloader each own their own directory on external flash.
struct Layout {
    static constexpr const char *Root = "/openosc";
    static constexpr const char *Update = "/openosc/UPDATE";           // Firmware images (.OSC) for Recovery.
    static constexpr const char BootUpdate[] = "/oscboot/UPDATE";
    static constexpr const char BootSettings[] = "/oscboot/SETTINGS";
    static constexpr const char *Settings = "/openosc/SETTINGS";
    static constexpr const char *Ui = "/openosc/UI";                   // Theme and its icons.
    static constexpr const char *Calibration = "/openosc/CALIBRATION";
    static constexpr const char *Screenshots = "/openosc/SCREENSHOTS";
    static constexpr const char *Captures = "/openosc/CAPTURES";
    static constexpr const char *Logs = "/openosc/LOGS";
    static constexpr const char *SettingsCopyDirectory = "/openosc/SETCOPY";
    // Parents before children. Writers create the deferred directories when they first need them.
    struct Directory { const char *path; bool deferred; };
    static constexpr Directory Directories[] = {
        {Root, false}, {Update, false}, {Settings, false}, {Ui, false}, {Calibration, false},
        {SettingsCopyDirectory, true}, {Screenshots, true}, {Captures, true}, {Logs, true},
        {BootUpdate, true}, {BootSettings, true},
    };
};
} // namespace openosc::storage
