#include "openosc/platform/watchdog.hpp"
#include "openosc/platform/board.hpp"
#include "openosc/display/display.hpp"
namespace openosc {
void Display::progress(const char* stage, uint32_t done, uint32_t total) {
    rectangle(8, 166, 304, 48, Background);
    text(8, 168, stage, Cyan);
    rectangle(8, 184, 304, 10, Selected);
    const uint32_t percent = total ? uint64_t(done) * 100 / total : 0;
    rectangle(8, 184, percent > 100 ? 304 : percent * 304 / 100, 10, Green);
    number(8, 204, percent); text(30, 204, "/100");
    boot_diagnostics.progress = percent;
    present();
    Watchdog::progress(); // Recovery's progress screens report real steps (update, FAT check).
    Board::service();
}
}
