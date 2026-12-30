# Troubleshooting

| Symptom | What to check |
|---|---|
| Scope starts the Application instead of the menu | Hold F1 **or** F2 before resetting and keep it held through startup. |
| Image is missing from the picker | Check the folder and extension: `/openosc/UPDATE` for Applications, `/oscboot/UPDATE` for bootloader packages on 0.3.x. Eject the USB disk on the computer. |
| Image is rejected | Check the MCU in the filename. Use an intact `.OSC`, a board-tagged Application `.BIN`, or the matching `.obl`. A `.ZTK`, untagged BIN, or SWD segment is not an Application update. |
| Application installation was interrupted | Enter the bootloader menu and reinstall the complete Application file. |
| Blue fault notice | OSCBoot recorded a processor fault or unexpected interrupt before resetting. On 0.3.x, F1 on the short notice opens a compact diagnostic log; any other key enters Recovery. In the detailed view, any key enters Recovery. Choose the initial view in **SETTINGS**. |
| **SWD RECOVERY NEEDED**, or a blank display after an interrupted loader write | A bootloader write failed or the boot-time check found a missing or damaged loader image. [Restore the matching OSCBoot HEX via SWD](Installation.md). A damaged loader cannot always display an error. |
| Programmer refuses a flash range | On STM32, check the read-protection level first. Level 1 requires a destructive unlock before SWD programming; follow the [backup and unlock prerequisites](Installation.md). If flash is already accessible, check the selected MCU, address and erase geometry rather than unlocking again. |

![Blue OSCBoot error screen reading “SWD RECOVERY NEEDED”](../images/oscboot-swd-recovery.png)

If you see this message, pressing a key will not open Recovery. Follow the [SWD repair instructions](Installation.md).

Report boot, SWD installation and bootloader self-update (`.obl`) failures to [OSCBoot](https://github.com/Sarulean/OSCBoot/issues/new/choose). Report other Recovery issues, including Application installs (`.OSC` / board-tagged `.BIN`), USB disk, FAT and calibration, to [OpenOSC upstream](https://github.com/bve/OpenOSC/issues/new/choose). Include the scope model, MCU, version, filename and last visible message. For help with those inherited features, see [OpenOSC Recovery](https://github.com/bve/OpenOSC/wiki/Recovery).
