#include "openosc/platform/watchdog.hpp"
#include "openosc/platform/board.hpp"
#include "openosc/platform/input.hpp"
#include "openosc/platform/handoff.hpp"
#include "openosc/platform/recovery_request.hpp"
#include "openosc/platform/reset_record.hpp"
#include "openosc/recovery/controller.hpp"
#include "openosc/update/crc32.hpp"
#include "openosc/update/loader_update.hpp"

// The OpenOSC Application looks for this marker before posting an install request.
extern "C" __attribute__((section(".bootstrap.install_request"), used))
const uint32_t openosc_recovery_install_marker[4] = {
    openosc::RecoveryRequest::InstallMarker[0], openosc::RecoveryRequest::InstallMarker[1],
    openosc::RecoveryRequest::InstallMarker[2], openosc::RecoveryRequest::InstallMarker[3]};

__attribute__((section(".loader_version"), used, aligned(1)))
static constexpr openosc::loader::VersionRecord loaderVersion = {"OSCVER1", OSCBOOT_VERSION};

int main() {
    using namespace openosc;
    Display::takeBootFrame(); // Discard a marker left by an older app that did not consume it.
    if (!Board::initialize()) Watchdog::fatal(boot_diagnostics.error);
    Display screen;
    if (!loader::installedIntact()) {
        if (screen.initialize()) screen.haltForSwdRecovery();
        Watchdog::fatal(2); // Display unavailable. Never fall through to the Application or Recovery.
    }
    Board::delay(30);
    const auto request = RecoveryRequest::take();
    // Recovery itself faulted last time: its menu, not an auto-start into the same fault (taken once).
    const bool faulted = ResetRecord::takeRecoveryFault(ResetRecord::retained());
    const bool menuKeyHeld = (Keypad::read() & (Keypad::F1 | Keypad::F2)) != 0;
    UpdateOperation update(screen);
    NorFlash nor;
    BlockDevice disk(nor);
    Filesystem fs(disk);
    UsbMassStorage usb(disk);
    FatCheckOperation fatCheck(disk, screen);
    RecoveryController controller(screen, nor, fs, usb, update, fatCheck, disk);
    const auto& prefs = controller.loadBootSettings();
    const bool recoveryRequested = menuKeyHeld || request.recovery || faulted || prefs.startInRecovery;
    bool logoShown = false;
    // Show the logo while CRC checks run. A damaged application still falls back to the menu.
    if (!recoveryRequested && prefs.splashSeconds) logoShown = screen.initialize(true);
    const uint32_t splashStart = Board::milliseconds();
    boot_diagnostics.factoryCrc = Crc32::compute(reinterpret_cast<const void*>(layout::FactoryBase), layout::FactoryBytes);
    if (!recoveryRequested && update.installed() && nor.restoreLegacyAddressing()) {
        if (logoShown) {
            const uint32_t duration = prefs.splashSeconds * 1000U;
            // Bound each wait: the longest preference exceeds the watchdog's stall window.
            for (uint32_t elapsed = Board::milliseconds() - splashStart; elapsed < duration;
                 elapsed = Board::milliseconds() - splashStart) {
                Watchdog::progress();
                const uint32_t remaining = duration - elapsed;
                Board::delay(remaining < 100 ? remaining : 100);
            }
            screen.offerBootFrame();
        }
        Handoff::jump(layout::VectorBase);
    }
    if (!logoShown && !screen.initialize()) {
        boot_diagnostics.error = 2;
        Watchdog::fatal(2);
    }
    boot_diagnostics.stage = 3;
    if (request.install && !menuKeyHeld && !faulted) controller.installOnStart(request.name);
    controller.run(faulted);
}
