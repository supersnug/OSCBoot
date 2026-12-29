#ifdef OPENOSC_RESET_LOADER
#include "openosc/display/display.hpp"
#include <cstring>

namespace openosc {
namespace {
void centered(Display& display, unsigned y, const char* label, uint16_t color, unsigned scale) {
    const auto length = std::strlen(label);
    if (!length) return;
    const auto width = (length * 6 - 1) * scale;
    const unsigned x = width < Display::Width ? (Display::Width - width) / 2 : 0;
    display.text(x, y, label, color, scale);
}
}

void Display::bootLogo() {
    constexpr uint16_t navy = 0x08c5, grid = 0x2229, trace = 0x3e9e;
    clear(navy);
    // A scope graticule and a single square pulse, drawn directly in RGB565.
    for (unsigned x = 112; x <= 208; x += 16) rectangle(x, 51, 1, 49, grid);
    for (unsigned y = 51; y <= 99; y += 16) rectangle(112, y, 97, 1, grid);
    rectangle(102, 82, 43, 3, trace);
    rectangle(142, 64, 3, 21, trace);
    rectangle(142, 64, 34, 3, trace);
    rectangle(173, 64, 3, 21, trace);
    rectangle(173, 82, 45, 3, trace);
    centered(*this, 116, "OSCBoot", White, 5);
    centered(*this, 168, "v" OSCBOOT_VERSION, trace, 2);
}

void Display::swdRecoveryNeeded(const char* detail) {
    clear(0x0195); // Deep blue; the entire screen remains legible in two colors.
    centered(*this, 75, "OSCBOOT", White, 2);
    centered(*this, 108, "SWD RECOVERY NEEDED", White, 2);
    centered(*this, 150, detail, White, 1);
    present();
}
}
#endif
