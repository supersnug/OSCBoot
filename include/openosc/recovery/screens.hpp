#pragma once
#include "openosc/display/display.hpp"
#include "openosc/recovery/catalog.hpp"
#include "openosc/recovery/settings.hpp"
#include "openosc/update/image.hpp"
#include "openosc/update/loader_update.hpp"
#include "openosc/storage/fat/checker.hpp"

namespace openosc {
class RecoveryScreens {
public:
    explicit RecoveryScreens(Display& screen) : screen_(screen) {}
    void menu(unsigned selected, uint32_t jedec, uint32_t bytes, const char* status, bool updateFolderError = false);
    void files(const ImageCatalog& catalog, unsigned selected);
    void settings(const BootSettings& prefs, unsigned selected);
    void faultDetails(const char* reason);
    void bootloaderConfirm(const char* filename, const loader::ImageInfo& image, bool yes);
    void bootloaderProgress(const char* filename, const char* footer);
    void calibration(unsigned channel, bool hex);
    // `fonts`: the package also brings a font pack (package format 2).
    void confirm(const char* title, const char* detail, bool yes,
                 const ImageHeader* image = nullptr, bool rawBinary = false, bool fonts = false);
    void deleteUpdate(const char* filename, bool bootloader, bool yes);
    void message(const char* title, const char* detail);
    void disconnect(bool yes);
    void fatReport(const fat::Report& report);
    void fatConfirm(const fat::Report& report, bool yes); // The report's remedy.
    void fatFormatConfirm(bool yes);
private:
    void fatRepairConfirm(const fat::Report& report, bool yes);
    void fatMirrorConfirm(const fat::Report& report, bool yes);
    void fatComputerConfirm(bool yes);
    void frame(const char* title, const char* footer);
    void choices(bool yes, const char* noLabel, const char* yesLabel);
    Display& screen_;
};
}
