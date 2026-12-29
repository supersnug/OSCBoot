#pragma once

namespace openosc::storage {
// Every OpenOSC file on the SPI flash lives under /openosc (application, Recovery, formatter, host tools).
// No file is read from or written to the volume root; nothing here falls back to it. Creating the
// tree: storage/directories.hpp.
struct Layout {
    static constexpr const char *Root = "/openosc";
    static constexpr const char *Update = "/openosc/UPDATE";           // Firmware images (.OSC) for Recovery.
    static constexpr const char *Backup = "/openosc/BACKUP";           // The manual factory boot backup.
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
        {Backup, true}, {SettingsCopyDirectory, true}, {Screenshots, true}, {Captures, true}, {Logs, true},
    };
    static constexpr const char *FactoryBackup = "/openosc/BACKUP/FACTORY_BOOT_08000000.bin";
    static constexpr const char *FactoryBackupTemporary = "/openosc/BACKUP/FACTORY_BOOT_08000000.tmp";
    static constexpr const char *FactoryBackupMetadata = "/openosc/BACKUP/FACTORY_BOOT_08000000.txt";
};
} // namespace openosc::storage
