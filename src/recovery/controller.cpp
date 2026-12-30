#include "openosc/platform/watchdog.hpp"
#include "openosc/recovery/controller.hpp"
#include "openosc/recovery/volume.hpp"
#include "openosc/storage/layout.hpp"
#include <cstdio>
#include <cstring>
#include "openosc/platform/board.hpp"
#include "openosc/platform/input.hpp"
#include "openosc/platform/reset_record.hpp"

namespace openosc {
const BootSettings& RecoveryController::loadBootSettings() {
    norReady_ = nor_.initialize();
    storageReady_ = norReady_ && disk_.initialize();
    if (storageReady_) {
        disk_.protect();
        if (fs_.mount(false)) {
            prefs_.load();
            fs_.unmount();
        }
    }
    return prefs_;
}
[[noreturn]] void RecoveryController::run(bool faulted) {
    if (faulted) {
        const char* reason = "PROCESSOR FAULT";
        if (boot_diagnostics.lastCause == uint32_t(ResetRecord::Cause::Interrupt)) {
            std::snprintf(detail_, sizeof detail_, "UNEXPECTED VECTOR %lu",
                          static_cast<unsigned long>(boot_diagnostics.lastDetail));
            reason = detail_;
        } else if (boot_diagnostics.lastPc) {
            std::snprintf(detail_, sizeof detail_, "FAULT AT PC %08lX",
                          static_cast<unsigned long>(boot_diagnostics.lastPc));
            reason = detail_;
        }
        bool detailed = prefs_.detailedFault;
        if (detailed) views_.faultDetails(reason);
        else screen_.bootError(reason, "PRESS ANY KEY TO CONTINUE");
        for (;;) {
            const auto key = Keypad::pressed();
            if (!detailed && (key & Keypad::F1)) {
                detailed = true;
                views_.faultDetails(reason);
            } else if (key) break;
            Watchdog::heartbeat();
            Board::delay(1);
        }
    }
    views_.menu(selected_, 0, 0, "INITIALIZING STORAGE...");
    Watchdog::heartbeat();
    Watchdog::progress();
    if (storageReady_ && !faulted) fatCheck_.inspectForStartup();
    if (!installName_[0]) {
        if (storageReady_) {
            updateFolderError_ = true;
            if (!disk_.readOnly()) prepareUpdateFolder();
        }
        showMain();
    }
    boot_diagnostics.stage = 4;
    while (true) {
        Watchdog::heartbeat(); // The one proof that Recovery's loop goes on (docs/WATCHDOG.md).
        if (installName_[0]) installRequested();
        Board::service();
        usb_.service();
        usb_.state();
        const uint32_t key = Keypad::pressed();
        if (key) onKey(key);
        serviceFormat();
        boot_diagnostics.action = uint32_t(state_) | (uint32_t(action_) << 8);
    }
}
// The SCPI install request verifies and starts the image without prompts. Ask means keep here.
// Any failure leaves its message and the installed application as the installer left it; MENU opens
// the main menu. The request was taken before anything else, so a reset here never repeats it.
void RecoveryController::installRequested() {
    Watchdog::expect(LongOperationMs);
    const bool plain = !std::strpbrk(installName_, "/\\:");
    std::snprintf(imagePath_, sizeof imagePath_, "%s/%s", storage::Layout::Update, installName_);
    installName_[0] = 0;
    if (!plain) { message("IMAGE REJECTED", "INVALID FILE NAME"); return; }
    if (!openBranch(storage::Layout::Update)) return;
    if (!update_.inspect(imagePath_)) { message("IMAGE REJECTED", update_.error()); return; }
    if (!installImage()) return;
    if (prefs_.afterUpdate[FirmwareDelete] == UpdateChoice::Always) deleteUpdate();
    action_ = Action::Launch;
    perform();
}
void RecoveryController::message(const char* title, const char* detail) {
    state_ = State::Message;
    views_.message(title, detail);
}
void RecoveryController::showMain() {
    const char* status = disk_.error();
    if (storageReady_) {
        const bool ready = fs_.unmount();
        if (ready && disk_.owner() == MediaOwner::Local && !disk_.readOnly()) fatCheck_.inspectForStartup(false);
        status = !ready || !usb_.start() ? "USB DISK START FAILED"
               : disk_.readOnly(MediaOwner::Host) ? "USB READ ONLY. CHECK FAT"
               : disk_.readOnly() ? "USB WRITABLE FOR REPAIR ON PC" : "USB DISK AVAILABLE";
    }
    state_ = State::Main;
    views_.menu(selected_, nor_.geometry().jedecId, nor_.geometry().capacity,
                status ? status : "STORAGE NOT AVAILABLE", updateFolderError_);
}
void RecoveryController::prepareUpdateFolder() {
    const auto& report = fatCheck_.report();
    if (disk_.readOnly() || report.needsExplicitRepair()) { updateFolderError_ = true; return; }
    updateFolderError_ = false;
    const char* branches[] = {storage::Layout::Update, storage::Layout::BootUpdate, storage::Layout::BootSettings};
    for (auto branch : branches) {
        if (RecoveryVolume::open(fs_, storageReady_, branch, report).status != RecoveryVolume::Status::Ready) {
            updateFolderError_ = true;
            break;
        }
    }
}
bool RecoveryController::openBranch(const char* branch) {
    if (storageReady_) {
        Watchdog::expect(LongOperationMs);
        // The host has released the disk. Check the current FAT before permitting a local write.
        if (!fs_.unmount() || disk_.readOnly() || !fatCheck_.reconcile()) {
            message("DISK READ ONLY", "RUN CHECK FAT");
            return false;
        }
    }
    const auto volume = RecoveryVolume::open(fs_, storageReady_, branch, fatCheck_.report());
    if (volume.status == RecoveryVolume::Status::Ready) {
        return true;
    }
    RecoveryVolume::detail(volume, branch, disk_.error(), detail_, sizeof detail_);
    message(RecoveryVolume::title(volume.status), detail_);
    return false;
}
bool RecoveryController::releaseHost() {
    const auto result = usb_.stop();
    if (result == UsbMassStorage::Stop::Confirm) {
        state_ = State::Disconnect;
        yes_ = false;
        views_.disconnect(yes_);
        return false;
    }
    if (result == UsbMassStorage::Stop::Failed) {
        message("USB ERROR", "CANNOT RELEASE THE DISK");
        return false;
    }
    // Only a clean check after the computer's repair allows local writes again.
    if (disk_.endHostRepair()) fatCheck_.inspectForStartup(false);
    return true;
}
void RecoveryController::begin(Action action) {
    action_ = action;
    if (action == Action::Calibration) {
        state_ = State::Calibration;
        views_.calibration(channel_, hex_);
        return;
    }
    if (!releaseHost()) return;
    if (action == Action::Settings) {
        if (!openBranch(storage::Layout::BootSettings)) return;
        if (!prefs_.load()) { message("SETTINGS UNAVAILABLE", "CANNOT READ SAVED PREFERENCES"); return; }
        edited_ = prefs_;
        settingRow_ = 0;
        state_ = State::Settings;
        views_.settings(edited_, settingRow_);
        return;
    }
    if (action == Action::CheckFat) { checkFat(); return; } // The explicit check reports everything.
    if (action == Action::Update || action == Action::UpdateBootloader) {
        const bool bootloader = action == Action::UpdateBootloader;
        if (!openBranch(bootloader ? storage::Layout::BootUpdate : storage::Layout::Update)) return;
        if (!catalog_.open(bootloader)) {
            char detail[40];
            std::snprintf(detail, sizeof detail, "CANNOT READ %s", catalog_.directory());
            message("FAT ERROR", detail); return;
        }
        file_ = 0;
        state_ = State::Files;
        views_.files(catalog_, file_);
    } else {
        if (action == Action::Launch && !update_.installed(true)) {
            message("CANNOT START APPLICATION", update_.error());
            return;
        }
        yes_ = false;
        state_ = State::Confirm;
        drawConfirm();
    }
}
void RecoveryController::onKey(uint32_t key) {
    switch (state_) {
    case State::Main:
        if (key & Keypad::Up) selected_ = (selected_ + RecoveryItemCount - 1) % RecoveryItemCount;
        if (key & Keypad::Down) selected_ = (selected_ + 1) % RecoveryItemCount;
        if (key & Keypad::Menu) begin(RecoveryItems[selected_].action);
        else if (key & (Keypad::Up | Keypad::Down)) showMain();
        break;
    case State::Disconnect: disconnectKey(key); break;
    case State::FatReport: fatReportKey(key); break;
    case State::Formatting: break; // The confirmed metadata rewrite must finish before other actions.
    case State::Files: filesKey(key); break;
    case State::Settings: settingsKey(key); break;
    case State::Confirm: case State::DeleteUpdate: case State::FinishUpdate: confirmKey(key); break;
    case State::DeleteError:
        if (key & (Keypad::Menu | Keypad::F4)) offerFinish();
        break;
    case State::Message:
        if (key & (Keypad::Menu | Keypad::F4)) showMain();
        break;
    case State::Calibration:
        if (key & Keypad::F4) { showMain(); break; }
        if (key & (Keypad::Left | Keypad::Right)) channel_ ^= 1;
        if (key & (Keypad::Menu | Keypad::Up | Keypad::Down)) hex_ = !hex_;
        views_.calibration(channel_, hex_);
        break;
    }
}
}
