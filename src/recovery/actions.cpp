#include "openosc/platform/watchdog.hpp"
#include "openosc/recovery/controller.hpp"
#include "openosc/storage/layout.hpp"
#include "openosc/platform/input.hpp"
#include "openosc/platform/handoff.hpp"
#include "openosc/platform/power.hpp"
#include "openosc/platform/board.hpp"
#include "openosc/platform/system_reset.hpp"
#include "openosc/update/loader_update.hpp"

namespace openosc {
void RecoveryController::filesKey(uint32_t key) {
    if (key & Keypad::F4) { showMain(); return; }
    unsigned count = catalog_.count();
    if (count && (key & Keypad::Up)) file_ = (file_ + count - 1) % count;
    if (count && (key & Keypad::Down)) file_ = (file_ + 1) % count;
    unsigned page = catalog_.page();
    if ((key & Keypad::Left) && page) --page;
    if ((key & Keypad::Right) && (page + 1) * ImageCatalog::PageSize < catalog_.total()) ++page;
    if (page != catalog_.page()) {
        if (!catalog_.load(page)) { message("FAT ERROR", "CANNOT READ IMAGE DIRECTORY"); return; }
        file_ = 0;
    }
    if ((key & Keypad::Menu) && count) {
        if (!catalog_.path(file_, imagePath_, sizeof imagePath_)) {
            message("IMAGE REJECTED", "IMAGE PATH TOO LONG");
            return;
        }
        if (action_ == Action::UpdateBootloader) {
            Watchdog::expect(LongOperationMs);
            views_.bootloaderProgress(catalog_.name(file_), "");
            if (const char* error = loader::stage(imagePath_, screen_)) { message("LOADER REJECTED", error); return; }
        } else if (!update_.inspect(imagePath_)) { message("IMAGE REJECTED", update_.error()); return; }
        yes_ = false;
        state_ = State::Confirm;
        drawConfirm();
    } else views_.files(catalog_, file_);
}
void RecoveryController::drawConfirm() {
    if (state_ == State::DeleteUpdate) {
        views_.deleteUpdate(catalog_.name(file_), action_ == Action::UpdateBootloader, yes_);
        return;
    }
    if (state_ == State::FinishUpdate) {
        if (action_ == Action::UpdateBootloader)
            views_.confirm("BOOTLOADER UPDATED. RESTART?", loader::stagedInfo().version, yes_);
        else views_.confirm("UPDATE COMPLETE. START APPLICATION?", update_.image().version, yes_);
        return;
    }
    switch (action_) {
    case Action::UpdateBootloader:
        views_.bootloaderConfirm(catalog_.name(file_), loader::stagedInfo(), yes_); break;
    case Action::Update:
        views_.confirm("INSTALL FIRMWARE?", catalog_.name(file_), yes_, &update_.image(), update_.rawBinary(),
                       PackageValidator::find(update_.package(), ResourceKind::Fonts) != nullptr); break;
    case Action::Launch:
        views_.confirm("START APPLICATION?", update_.image().version, yes_); break;
    case Action::PowerOff:
        views_.confirm("POWER OFF?", "ALL DISK OPERATIONS ARE COMPLETE", yes_); break;
    case Action::CheckFat:
        views_.fatConfirm(fatCheck_.report(), yes_); break;
    case Action::Format: views_.fatFormatConfirm(yes_); break;
    case Action::Calibration: case Action::Settings: break;
    }
}
void RecoveryController::settingsKey(uint32_t key) {
    if (key & Keypad::F4) { showMain(); return; }
    if (key & Keypad::Menu) {
        if (edited_.splashSeconds != prefs_.splashSeconds || edited_.startInRecovery != prefs_.startInRecovery
            || edited_.detailedFault != prefs_.detailedFault || edited_.afterUpdate != prefs_.afterUpdate) {
            if (!edited_.save()) { message("SETTINGS NOT SAVED", "CHECK EXTERNAL DISK"); return; }
            prefs_ = edited_;
        }
        showMain();
        return;
    }
    constexpr unsigned rows = BootSettings::RowCount;
    if (key & Keypad::Up) settingRow_ = (settingRow_ + rows - 1) % rows;
    if (key & Keypad::Down) settingRow_ = (settingRow_ + 1) % rows;
    if (key & (Keypad::Left | Keypad::Right)) {
        if (settingRow_ == 0) {
            constexpr unsigned count = sizeof(BootSettings::Durations);
            for (unsigned i = 0; i < count; ++i) {
                if (edited_.splashSeconds != BootSettings::Durations[i]) continue;
                const unsigned next = (key & Keypad::Right) ? i + 1 : i + count - 1;
                edited_.splashSeconds = BootSettings::Durations[next % count];
                break;
            }
        } else if (settingRow_ == 1) edited_.startInRecovery = !edited_.startInRecovery;
        else if (settingRow_ == 2) edited_.detailedFault = !edited_.detailedFault;
        else {
            auto& choice = edited_.afterUpdate[settingRow_ - BootSettings::FirstUpdateRow];
            choice = UpdateChoice((unsigned(choice) + ((key & Keypad::Right) ? 1 : 2)) % 3);
        }
    }
    views_.settings(edited_, settingRow_);
}
// F2 and F3 take the negative and positive choices without navigating first.
void RecoveryController::confirmKey(uint32_t key) {
    if ((key & (Keypad::F2 | Keypad::F4)) || ((key & Keypad::Menu) && !yes_)) {
        if (state_ == State::DeleteUpdate) afterDelete(false);
        else if (state_ == State::FinishUpdate) showMain();
        else if (action_ == Action::Update || action_ == Action::UpdateBootloader) {
            state_ = State::Files;
            views_.files(catalog_, file_);
        }
        else if (action_ == Action::CheckFat) { state_ = State::FatReport; views_.fatReport(fatCheck_.report()); }
        else showMain();
        return;
    }
    if ((key & Keypad::F3) || ((key & Keypad::Menu) && yes_)) {
        if (state_ == State::DeleteUpdate) afterDelete(true);
        else if (state_ == State::FinishUpdate) leaveRecovery();
        else perform();
    } else if (key & (Keypad::Left | Keypad::Right)) { yes_ = !yes_; drawConfirm(); }
}
bool RecoveryController::installImage() {
    Watchdog::expect(LongOperationMs);
    screen_.clear();
    // Fonts are published on the volume: only while Recovery, not the USB host, owns it.
    if (disk_.owner() != MediaOwner::Local) { message("UPDATE FAILED", "USB HOST STILL OWNS THE DISK"); return false; }
    if (!update_.install(imagePath_)) { message("UPDATE FAILED", update_.error()); return false; }
    if (!update_.installed(true)) { message("CANNOT START APPLICATION", update_.error()); return false; }
    return true;
}
FRESULT RecoveryController::deleteUpdate() {
    Watchdog::expect(LongOperationMs);
    // FatFs syncs the volume before a successful unlink returns.
    if (disk_.owner() != MediaOwner::Local || disk_.readOnly()) return FR_NOT_READY;
    if (!fs_.mounted() && !fs_.mount(false)) return fs_.result();
    const auto result = f_unlink(imagePath_);
    return result == FR_NO_FILE ? FR_OK : result;
}
void RecoveryController::afterInstall() {
    const auto choice = prefs_.afterUpdate[action_ == Action::UpdateBootloader ? BootDelete : FirmwareDelete];
    if (choice == UpdateChoice::Ask) {
        state_ = State::DeleteUpdate;
        yes_ = false; // Keep by default.
        drawConfirm();
    } else afterDelete(choice == UpdateChoice::Always);
}
void RecoveryController::afterDelete(bool remove) {
    if (remove) {
        const auto result = deleteUpdate();
        if (result != FR_OK) {
            std::snprintf(detail_, sizeof detail_, "CANNOT DELETE FILE (FATFS %d)", int(result));
            state_ = State::DeleteError;
            views_.message("UPDATE INSTALLED", detail_);
            return;
        }
    }
    offerFinish();
}
void RecoveryController::offerFinish() {
    const auto choice = prefs_.afterUpdate[action_ == Action::UpdateBootloader ? BootRestart : FirmwareStart];
    if (choice == UpdateChoice::Ask) {
        state_ = State::FinishUpdate;
        yes_ = true;
        drawConfirm();
    } else if (choice == UpdateChoice::Always) leaveRecovery();
    else showMain();
}
void RecoveryController::perform() {
    if (action_ == Action::UpdateBootloader) {
        if (disk_.owner() != MediaOwner::Local || !fs_.unmount()) {
            message("STORAGE ERROR", "CANNOT RELEASE UPDATE FILE"); return;
        }
        Watchdog::expect(LongOperationMs);
        views_.bootloaderProgress(catalog_.name(file_), "DO NOT POWER OFF");
        if (loader::install(screen_)) screen_.haltForSwdRecovery();
        // Keep the only rollback copy. Never offer post-update deletion for stock.
        if (loader::stagedInfo().stock) {
            state_ = State::FinishUpdate;
            yes_ = true;
            drawConfirm();
            return;
        }
        afterInstall();
        return;
    }
    if (action_ == Action::Update) {
        if (installImage()) afterInstall();
        return;
    }
    Watchdog::expect(LongOperationMs);
    if (action_ == Action::CheckFat) {
        repairFat();
    } else if (action_ == Action::Format) {
        formatStorage();
    } else leaveRecovery();
}
void RecoveryController::leaveRecovery() {
    Watchdog::expect(LongOperationMs);
    if (!fs_.unmount() || usb_.stop() != UsbMassStorage::Stop::Done) {
        message("STORAGE ERROR", "CANNOT FINISH DISK OPERATIONS");
        return;
    }
    if (storageReady_ && !disk_.readOnly()) fatCheck_.inspectForStartup(false);
    if (norReady_ && !nor_.restoreLegacyAddressing()) {
        message("STORAGE ERROR", "CANNOT FINISH DISK OPERATIONS");
        return;
    }
    if (action_ == Action::UpdateBootloader) {
        // F2 may still be down from KEEP. Don't turn that answer into a Recovery boot.
        while (Keypad::read() & (Keypad::F1 | Keypad::F2)) {
            Watchdog::heartbeat();
            Board::delay(1);
        }
        SystemReset::now();
    }
    if (action_ == Action::PowerOff) PowerControl::powerOff();
    Handoff::jump(layout::VectorBase);
}
}
