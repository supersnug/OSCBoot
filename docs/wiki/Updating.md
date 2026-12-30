# Update from the device

Hold **F1 or F2** at reset. On **0.3.x**, copy Application `.OSC` or `.BIN` files to `/openosc/UPDATE`, or copy an OSCBoot `.obl` to `/oscboot/UPDATE`. Safely eject the USB disk, then choose **UPDATE FIRMWARE** or **UPDATE BOOTLOADER** respectively. Each picker reads only its own folder.

**Installing 0.3.1 from 0.2.x?** The installed version still looks in `/openosc/UPDATE` for the `.obl`. Use **UPDATE BOOTLOADER** if available, otherwise **UPDATE FIRMWARE**. After the upgrade, use `/oscboot/UPDATE` for future `.obl` files. Existing files are not moved.

![Bootloader self-update screens: select a package, confirm replacement, write and verify flash](../images/oscboot-v0.2.2-self-update-sequence.png)

The same selection, confirmation, write and verification screens apply to **0.3.0 and 0.3.1**. The screenshot shows the older `/openosc/UPDATE` path; on 0.3.x, select your `.obl` from `/oscboot/UPDATE`.

| File | What it changes |
|---|---|
| Board-matched `.OSC` or board-tagged OpenOSC Application `.BIN` | Installs and verifies the Application at its linked address. By default you can then delete the update file and choose whether to start the Application. |
| Board-matched OSCBoot `.obl` | Replaces OSCBoot after a separate **REPLACE BOOTLOADER?** confirmation. Keep power connected through verification. By default you can then delete the `.obl` and choose whether to restart. |
| `.hex` or address-suffixed OSCBoot `.bin` | SWD programmer inputs for [first installation or repair](Installation.md). Do not select these as Application updates. |

The bootloader confirmation shows the selected image’s version, byte count and CRC32. The count and CRC cover the two installed segments in package order (reset, then body), excluding the `.obl` header. Older packages without a version field show **UNKNOWN** and remain installable.

In **SETTINGS**, each update type has separate **Ask** (default), **Always** and **Never** choices for deletion and for restarting or starting the Application. Skipping the restart or launch returns to Recovery. A restart uses the normal startup configuration. An unattended install requested by OpenOSC always starts the verified Application without prompting; it keeps the file unless firmware deletion is set to **Always**.

An interrupted Application write leaves OSCBoot available for another attempt. An interrupted **bootloader** write can require SWD even if the display stays blank. Keep the correct HEX and SWD backup before starting a self-update.

Upstream references: [OpenOSC Recovery](https://github.com/bve/OpenOSC/wiki/Recovery), [Application updates](https://github.com/bve/OpenOSC/wiki/Updating), and [device files](https://github.com/bve/OpenOSC/wiki/Files-on-the-Device).
