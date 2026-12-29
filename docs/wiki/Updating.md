# Update from the device

Hold **F1 or F2** at reset. Copy the image to `/openosc/UPDATE` on the USB disk and safely eject it on the computer. Choose **UPDATE FIRMWARE** for Application `.OSC` or `.BIN` files, or **UPDATE BOOTLOADER** for an OSCBoot `.obl`. Each picker shows only its own file types. If your installed build has no **UPDATE BOOTLOADER** option, select the `.obl` under **UPDATE FIRMWARE** instead. This also applies to the original v0.2.1 build.

| File | What it changes |
|---|---|
| Board-matched `.OSC` or board-tagged OpenOSC Application `.BIN` | Installs and verifies the Application at its linked address, then starts it. Later boots use the installed copy. |
| Board-matched OSCBoot `.obl` | Replaces OSCBoot itself after a separate **REPLACE BOOTLOADER?** confirmation. Do not power off before it restarts. |
| `.hex` or address-suffixed OSCBoot `.bin` | SWD programmer inputs for [first installation or repair](Installation.md). Do not select these as Application updates. |

An interrupted Application write leaves OSCBoot available for another attempt. An interrupted **bootloader** write can require SWD even if the display stays blank. Keep the correct HEX and SWD backup before starting a self-update.

Upstream references: [OpenOSC Recovery](https://github.com/bve/OpenOSC/wiki/Recovery), [Application updates](https://github.com/bve/OpenOSC/wiki/Updating), and [device files](https://github.com/bve/OpenOSC/wiki/Files-on-the-Device).
