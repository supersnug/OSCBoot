# Troubleshooting

| Symptom | What to check |
|---|---|
| Scope starts the Application instead of the menu | Hold F1 **or** F2 before resetting and keep it held through startup. |
| Image is missing from the picker | Check `/openosc/UPDATE`, the file extension, and that the computer has ejected the USB disk. |
| Image is rejected | Check the MCU in the filename. Use an intact `.OSC`, a board-tagged Application `.BIN`, or the matching `.obl`. A `.ZTK`, untagged BIN, or SWD segment is not an Application update. |
| Application installation was interrupted | Enter the bootloader menu and reinstall the complete Application file. |
| **SWD RECOVERY NEEDED**, or a blank display after an interrupted loader write | The reset vector may no longer be usable. [Restore the matching OSCBoot HEX via SWD](Installation.md). A damaged loader cannot always display an error. |
| Programmer refuses a flash range | Verify its MCU support, sector geometry and existing SWD access. Stop if it requires mass erase or a security-level change. |

For inherited FAT and calibration features, see [OpenOSC Recovery](https://github.com/bve/OpenOSC/wiki/Recovery) and [OpenOSC troubleshooting](https://github.com/bve/OpenOSC/wiki/Troubleshooting). When [reporting an OSCBoot issue](https://github.com/Sarulean/OSCBoot/issues), include the MCU, OSCBoot version, filename, last visible message, and whether the failure happened during an Application or a bootloader update.
