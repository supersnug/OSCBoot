# OSCBoot for the ZT-706S

There is one bootloader and one Application. At reset the bootloader samples the keys, checks the installed OpenOSC Application, and either boots it or displays its own recovery UI. Hold **F1 or F2** for the UI. Missing or invalid Application firmware also opens recovery. No vendor bootloader, `.ZTK`, or separately installed Recovery image is required.

`src/main.cpp` is the bootloader entry after startup. `src/recovery/` contains its menu, USB disk, and installer; it is linked into the same ELF. `ld/reset_loader.ld` places the bytes of that ELF in two nonadjacent flash ranges. Both ranges belong to the same program. The reset handler relocates code, constants and interrupt handlers to RAM before the bootloader operates on flash.

## Images and build

| Processor in the scope | First install / SWD repair | Bootloader field update |
|---|---|---|
| Original STM32H7B0 | `OSCBoot-ZT706S-STM32H7B0.hex` | `OSCBoot-ZT706S-STM32H7B0.obl` |
| Replacement GD32H737VMT6 | `OSCBoot-ZT706S-GD32H737.hex` | `OSCBoot-ZT706S-GD32H737.obl` |

The prebuilt files are in `dist/`. `pio run` builds both; outputs go to `.pio/build/zt706s_bootloader/` and `.pio/build/zt706s_gd32h737_bootloader/`. Each HEX is **one addressed bootloader image**. Two address-suffixed BINs contain the same bytes for programmers that require individually addressed writes. The generic PlatformIO `firmware.bin` contains only the reset segment.

## SWD installation or repair

The factory STM32H7B0 hardware checked for this guide had **RDP Level 1**, with proprietary code readout protection (**PCROP**) and write protection (**WRP**) both disabled. On that hardware, RDP alone blocked SWD reads and writes to internal flash; no PCROP or WRP change was needed.

1. Identify the MCU and check protection with a programmer that supports its flash geometry. Connect under reset if the installed bootloader no longer runs.
2. **STM32H7B0 at RDP Level 1** (for example, `0xBB`): SWD cannot read or program internal flash. Unlocking to Level 0 is required and mass-erases internal flash, including calibration at `0x0801C000–0x0801FFFF` and the installed Application. Before unlocking, use **BACKUP FACTORY BOOT** in **OpenOSC Recovery** on the instrument. It dumps and verifies the first 128 KiB of STM32 flash, including calibration. Copy `/openosc/BACKUP/FACTORY_BOOT_08000000.bin` and its `.txt` metadata off the USB disk and verify the copy as described in the [installation guide](wiki/Installation.md). Without a verified backup of **this unit's** factory data, stop before the unlock. Restore the erased factory data from that backup; OSCBoot's sparse HEX omits it.

   **STM32H7B0 already at Level 0:** skip the unlock. Back up the original flash over SWD, including at least `0x08000000–0x0801FFFF`. **GD32H737:** use the GD32 programmer's access checks and preserve the board data at `0x08020000–0x0803FFFF`. If an existing GD32 Application extends above `0x083A0000`, back it up and use a compatible smaller Application.
3. Once flash is accessible, halt the MCU and program the matching HEX. Erase **only sectors containing records**, then verify against the file. Leave the option bytes, bank and boot address unchanged during programming. If the tool cannot erase sparse ranges separately, use the two addressed BINs: write and verify the higher-address segment first, then `08000000`, keeping the MCU halted between them.
4. Read back the reserved factory-data sectors and compare them with the backup. Hold F1 or F2 and reset. Confirm the bootloader UI and calibration before installing an Application. A compatible Application can be kept if it was not erased. Replacing the vendor bootloader does not convert a stock oscilloscope Application to OpenOSC format.

## Flash ownership (exclusive end addresses)

| MCU | Bootloader-owned ranges | Factory data excluded from writes | Application header / vectors | Application limit |
|---|---|---|---|---|
| STM32 | `[08000000,0801C000)` and `[08020000,08040000)` | `[0801C000,08020000)` | `08040000` / `08040400` | `08200000` |
| GD32 | `[08000000,08020000)` and `[083A0000,083C0000)` | `[08020000,08040000)` | `08040000` / `08040400` | `083A0000` |

The loader reservations are **240 KiB on STM32** and **256 KiB on GD32**. On STM32, the vector table at `08020000` lets an existing OpenOSC Application return to the same bootloader using its original ABI. The hardware reset table at `08000000` contains the same handler addresses. On GD32, reset already enters at `08000000`. The additional GD32 reservation takes the top 128 KiB out of the Application install range; oversized images are rejected.

The STM32 map beyond the nominal 128 KiB relies on the ZT-706S/OpenOSC layout. The saved live capture did not establish SWD programmability over that range on every unit. The recovered `0.24.7` Application ends at `081BBA8C`, so bank 2 is Application space, not a scratch bank. No bank swap is performed. The 16 MiB external NOR's journal and checkpoint areas are not used for staging.

## Field use

On OSCBoot 0.3.x, copy Application files into `/openosc/UPDATE` or bootloader `.obl` files into `/oscboot/UPDATE`, safely eject the USB volume, and select **UPDATE FIRMWARE** or **UPDATE BOOTLOADER**, respectively. To install 0.3.1 from 0.2.x, put its `.obl` in the old `/openosc/UPDATE` directory. If the older menu has only **UPDATE FIRMWARE**, select it there.

**SETTINGS** controls the splash duration, startup destination and fault notice. Use the arrows to edit, **MENU** to save, or **F4** to discard. Preferences are stored in `/oscboot/SETTINGS` on external flash and survive both kinds of firmware update. Formatting the disk resets them. The defaults are a one-second splash, start the Application, and a short fault notice. Turning the splash off skips the logo entirely. Holding F1/F2 or recording a bootloader fault still enters Recovery.

- **`.OSC` or board-tagged `.BIN`:** validate the board, image bounds, vectors and checksums; install to the linked Application address and verify. An interrupted Application write leaves the bootloader available.
- **`.obl`:** the bootloader stages and validates the entire board-specific replacement in SRAM. After **REPLACE BOOTLOADER?** is confirmed, it erases the reset vector and programs both ranges except the first 16 bytes. It checks the flash readback against the package CRCs using the staged prefix in place of those erased bytes. Only on a match does it write the prefix and read back both complete ranges.
- After a successful manual update, Recovery offers to delete the source file, then restart (bootloader) or start the Application (firmware). Each choice has its own **Ask**, **Always**, or **Never** preference in **SETTINGS**. If you skip restart, the new bootloader takes effect on the next reset.
- On each boot, after board initialization and before starting the Application or opening Recovery, OSCBoot checks both installed segments against a board-specific CRC record embedded at build time. The check covers the same bytes for SWD and `.obl` installs and excludes factory data and the Application. Older `.obl` files remain installable; an older bootloader will retain its original startup behavior.
- An installer readback error or a failed boot-time check displays **SWD RECOVERY NEEDED** if the display still works. A damaged reset vector, startup code, or unreadable flash can prevent the check or screen from running. Reprogram the matching HEX via SWD. CRCs detect accidental corruption; they do not authenticate a publisher.

## Verification boundary

Both targets were cross-compiled against OpenOSC `v0.24.8` (`4b2ed0dc`). The generated HEX address/data records were checked against the SWD BINs. `tools/loader_update_test.cpp` exercises the real package reader and write sequence on a Linux host with simulated flash, including a wrong board, CRC failures, short files and a write failure injected at every operation. The simulation does not emulate brownouts within individual flash programming pulses, and hardware testing has not been confirmed for every model/MCU combination.
