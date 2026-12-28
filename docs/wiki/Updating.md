# Update from the device

Hold **F1 or F2** at reset. Copy the image to `/openosc/UPDATE` on the USB disk, safely eject it on the computer, then select **UPDATE FIRMWARE** in OSCBoot and choose the file.

| File | What it changes |
|---|---|
| Board-matched `.OSC` or board-tagged OpenOSC Application `.BIN` | Installs and verifies the Application at its linked address, then starts it. Later boots use the installed copy. |
| Board-matched OSCBoot `.obl` | Replaces OSCBoot itself after a separate **REPLACE BOOTLOADER?** confirmation. Keep power connected until reset. |
| `.hex` or address-suffixed OSCBoot `.bin` | SWD programmer inputs for [first installation or repair](Installation.md). Do not select these as Application updates. |

An interrupted Application write leaves OSCBoot available for another attempt. An interrupted **bootloader** write can require SWD even if the display stays blank. Keep the correct HEX and SWD backup before starting a self-update.

Upstream references: [OpenOSC Recovery](https://github.com/bve/OpenOSC/wiki/Recovery), [Application updates](https://github.com/bve/OpenOSC/wiki/Updating), and [device files](https://github.com/bve/OpenOSC/wiki/Files-on-the-Device).
