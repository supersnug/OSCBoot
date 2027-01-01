#include "openosc/recovery/screens.hpp"
#include "openosc/storage/layout.hpp"
#include <cstdio>
#include "openosc/calibration/record.hpp"
#include "openosc/recovery/action.hpp"
#include "openosc/platform/diagnostics.hpp"

namespace openosc {
namespace {
constexpr char ConfirmKeys[] = "F2=CANCEL  F3=CONFIRM  MENU=OK";
}
void RecoveryScreens::frame(const char* title, const char* footer) {
    screen_.clear();
    screen_.text(8, 10, title, Display::Cyan);
    screen_.rectangle(8, 24, 304, 1, Display::Selected);
    screen_.text(8, 226, footer, Display::Cyan);
}
void RecoveryScreens::menu(unsigned selected, uint32_t jedec, uint32_t bytes, const char* status, bool updateFolderError) {
    frame("", "UP/DOWN  MENU=OK  F4=BACK");
    screen_.text(8, 3, "OSCBoot " OSCBOOT_VERSION, Display::Cyan);
    screen_.text(8, 14, "Based on OpenOSC Recovery v" OPENOSC_VERSION);
    // The order the recovery guides give; FORMAT EXTERNAL DISK, which loses every file, set apart in red.
    for (unsigned i = 0; i < RecoveryItemCount; ++i) {
        const bool format = RecoveryItems[i].action == RecoveryAction::Format;
        const int y = 28 + int(i) * 16 + (format ? 4 : 0);
        if (format) screen_.rectangle(8, y - 3, 304, 1, Display::Red);
        if (i == selected) screen_.rectangle(8, y, 304, 16, Display::Selected);
        screen_.text(16, y + 4, RecoveryItems[i].label, format ? Display::Red : Display::White);
    }
    screen_.text(8, 164, "NOR:"); screen_.number(38, 164, jedec, 6, 16);
    screen_.number(92, 164, bytes / (1024 * 1024)); screen_.text(110, 164, "MIB");
    screen_.text(8, 184, status);
    if (updateFolderError) screen_.text(8, 204, "FOLDER ERROR. RUN CHECK / REPAIR FAT.", Display::Red);
    else {
        screen_.text(8, 199, "/openosc/UPDATE: OSC, BIN");
        screen_.text(8, 211, "/oscboot/UPDATE: OBL");
    }
    screen_.present();
}
void RecoveryScreens::files(const ImageCatalog& catalog, unsigned selected) {
    char title[40];
    std::snprintf(title, sizeof title, "SELECT %s %s", catalog.bootloader() ? "BOOTLOADER" : "FIRMWARE",
                  catalog.directory());
    frame(title, "LEFT/RIGHT=PAGE  MENU=OK  F4=BACK");
    screen_.text(8, 34, "PAGE:"); screen_.number(44, 34, catalog.page() + 1);
    screen_.text(110, 34, "FILES:"); screen_.number(152, 34, catalog.total());
    if (!catalog.count()) screen_.text(8, 66, catalog.bootloader() ? "NO BOOTLOADER FILES. COPY FROM PC."
                                                                   : "NO .OSC OR .BIN FILES. COPY FROM PC.");
    for (unsigned i = 0; i < catalog.count(); ++i) {
        if (i == selected) screen_.rectangle(8, 56 + i * 28, 304, 22, Display::Selected);
        screen_.text(12, 64 + i * 28, catalog.name(i));
    }
    screen_.present();
}
void RecoveryScreens::settings(const BootSettings& prefs, unsigned selected) {
    frame("OSCBoot SETTINGS", "UP/DOWN  L/R=CHANGE  MENU=SAVE  F4=CANCEL");
    screen_.rectangle(8, 40 + 24 * selected, 304, 18, Display::Selected);
    screen_.text(16, 45, "SPLASH DURATION");
    if (prefs.splashSeconds) {
        screen_.number(172, 45, prefs.splashSeconds);
        screen_.text(185, 45, "S");
    } else screen_.text(172, 45, "OFF");
    screen_.text(16, 69, "START AT");
    screen_.text(172, 69, prefs.startInRecovery ? "RECOVERY" : "APPLICATION");
    screen_.text(16, 93, "FAULT NOTICE");
    screen_.text(172, 93, prefs.detailedFault ? "DETAILED" : "SHORT");
    constexpr const char* labels[] = {"BOOT: DELETE FILE", "BOOT: RESTART", "FIRMWARE: DELETE FILE", "FIRMWARE: START APP"};
    constexpr const char* choices[] = {"ASK", "ALWAYS", "NEVER"};
    for (unsigned i = 0; i < UpdateOptionCount; ++i) {
        const unsigned y = 45 + 24 * (BootSettings::FirstUpdateRow + i);
        screen_.text(16, y, labels[i]);
        screen_.text(172, y, choices[unsigned(prefs.afterUpdate[i])]);
    }
    screen_.present();
}
void RecoveryScreens::faultDetails(const char* reason) {
    screen_.clear(0x03fa);
    screen_.text(8, 18, "FAILED: PREVIOUS BOOT");
    screen_.text(8, 42, reason);
    screen_.text(8, 66, "SOURCE: RECOVERY");
    screen_.text(8, 90, "PC:");   screen_.number(50, 90, boot_diagnostics.lastPc, 8, 16);
    screen_.text(8, 104, "LR:");  screen_.number(50, 104, boot_diagnostics.lastLr, 8, 16);
    screen_.text(8, 118, "CFSR:"); screen_.number(50, 118, boot_diagnostics.lastCfsr, 8, 16);
    screen_.text(8, 132, "HFSR:"); screen_.number(50, 132, boot_diagnostics.lastHfsr, 8, 16);
    screen_.text(8, 216, "PRESS ANY KEY TO ENTER RECOVERY");
    screen_.present();
}
void RecoveryScreens::confirm(const char* title, const char* detail, bool yes,
                              const ImageHeader* image, bool rawBinary, bool fonts) {
    frame(title, ConfirmKeys);
    screen_.text(8, 40, detail);
    if (image) {
        screen_.text(8, 64, "VERSION:"); screen_.text(62, 64, image->version);
        screen_.text(8, 82, "APP BYTES:"); screen_.number(74, 82, image->payloadBytes);
        screen_.text(8, 98, "APP CRC32:"); screen_.number(74, 98, image->payloadCrc, 8, 16);
        screen_.text(8, 116, rawBinary ? "RAW BIN: BOARD MARKER OK"
                             : fonts ? "APPLICATION AND LANGUAGE FONTS WILL BE REPLACED." : "APPLICATION WILL BE REPLACED.",
                     rawBinary ? Display::Green : Display::White);
    }
    choices(yes, "CANCEL", "CONFIRM");
    screen_.present();
}
void RecoveryScreens::bootloaderConfirm(const char* filename, const loader::ImageInfo& image, bool yes) {
    frame(image.stock ? "RESTORE STOCK BOOTLOADER?" : "REPLACE BOOTLOADER?", ConfirmKeys);
    screen_.text(8, 40, filename);
    screen_.text(8, 64, "VERSION:"); screen_.text(62, 64, image.version);
    screen_.text(8, 82, "IMAGE BYTES:"); screen_.number(86, 82, image.bytes);
    screen_.text(8, 98, "IMAGE CRC32:"); screen_.number(86, 98, image.crc, 8, 16);
    screen_.text(8, 116, "POWER LOSS MAY REQUIRE SWD");
    choices(yes, "CANCEL", "CONFIRM");
    screen_.present();
}
void RecoveryScreens::bootloaderProgress(const char* filename, const char* footer) {
    frame("UPDATE BOOTLOADER", footer);
    screen_.text(8, 40, filename);
    screen_.present();
}
void RecoveryScreens::deleteUpdate(const char* filename, bool bootloader, bool yes) {
    frame(bootloader ? "BOOTLOADER INSTALLED" : "FIRMWARE INSTALLED", "F2=KEEP  F3=DELETE  MENU=OK");
    screen_.text(8, 40, "DELETE UPDATE FILE?");
    screen_.text(8, 64, filename);
    choices(yes, "KEEP", "DELETE");
    screen_.present();
}
void RecoveryScreens::choices(bool yes, const char* noLabel, const char* yesLabel) {
    screen_.rectangle(yes ? 168 : 16, 130, 136, 28, Display::Selected);
    screen_.text(32, 141, noLabel); screen_.text(184, 141, yesLabel);
}
void RecoveryScreens::message(const char* title, const char* detail) {
    frame(title, "MENU=OK  F4=BACK");
    screen_.text(8, 48, detail); screen_.present();
}
void RecoveryScreens::disconnect(bool yes) {
    confirm("DISCONNECT USB DISK?", "USB DISK WILL DISCONNECT FROM THE PC.", yes);
    screen_.text(8, 64, "FINISH COPYING AND SAFELY EJECT ON THE PC.");
    screen_.text(8, 86, "RECONNECTS WHEN YOU RETURN TO MENU.");
    screen_.present();
}
void RecoveryScreens::calibration(unsigned channel, bool hex) {
    CalibrationRecord record;
    CalibrationData decoded;
    const bool valid = record.load(decoded);
    frame("FACTORY CALIBRATION (READ ONLY)", "L/R=CHANNEL  MENU=HEX/DEC  F4=BACK");
    screen_.text(8, 32, "CH:"); screen_.number(32, 32, channel + 1);
    screen_.text(62, 32, hex ? "HEX" : "DEC");
    screen_.text(104, 32, valid ? factoryRecordName(decoded.format()) : "CRC FAILED",
                 !valid ? Display::Red : decoded.format() == FactoryRecordFormat::Ambiguous ? Display::Cyan : Display::Green);
    if (valid) screen_.text(196, 32, "AUTO");
    for (unsigned row = 0; row < CalibrationRecord::Rows; ++row) {
        screen_.number(8, 48 + row * 12, row, 2);
        for (unsigned col = 0; col < CalibrationRecord::Columns; ++col)
            screen_.number(30 + col * 41, 48 + row * 12, record.value(channel, row, col), hex ? 4 : 5, hex ? 16 : 10);
    }
    // The identity calibration files are bound to (a compact record's own CRC; Ambiguous reads as long).
    screen_.text(8, 198, "ID CRC:");
    if (valid) screen_.number(62, 198, decoded.crc(), 4, 16); else screen_.text(62, 198, "----");
    screen_.text(168, 198, "BASE:0801C000");
    screen_.text(8, 210, "346B EXTRA:");
    for (unsigned i = 0; i < 4; ++i) screen_.number(80 + i * 42, 210, record.word(336 + i * 2), 4, 16);
    screen_.present();
}
}
