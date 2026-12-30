#pragma once

namespace openosc {
// IDs are reported in boot_diagnostics.action. ID 2 was the factory backup.
enum class RecoveryAction { Update, Calibration, CheckFat = 3, Launch, PowerOff, Format, UpdateBootloader, Settings };
struct RecoveryItem { RecoveryAction action; const char* label; };
inline constexpr RecoveryItem RecoveryItems[] = {
    {RecoveryAction::Update, "UPDATE FIRMWARE"},
    {RecoveryAction::UpdateBootloader, "UPDATE BOOTLOADER"},
    {RecoveryAction::Settings, "SETTINGS"},
    {RecoveryAction::Calibration, "VIEW CALIBRATION"},
    {RecoveryAction::CheckFat, "CHECK / REPAIR FAT"},
    {RecoveryAction::Launch, "START APPLICATION"},
    {RecoveryAction::PowerOff, "POWER OFF"},
    {RecoveryAction::Format, "FORMAT EXTERNAL DISK"}
};
inline constexpr unsigned RecoveryItemCount = sizeof RecoveryItems / sizeof *RecoveryItems;
}
