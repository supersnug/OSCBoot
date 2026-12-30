# Install via SWD

For the ZT-703S, read the [experimental ZT-703S guide](https://github.com/supersnug/OSCBoot/blob/main/docs/ZT703S_BOOTLOADER.md) before selecting an image. Use this procedure for a ZT-706S first installation or to restore OSCBoot after an interrupted self-update. If OSCBoot already starts, use [Updating](Updating.md) instead.

On the factory STM32H7B0 hardware checked for this guide, **RDP was Level 1**, and **PCROP and WRP were both off**. RDP alone blocked SWD reads and writes to internal flash. No PCROP or WRP change was needed.

1. Identify the **MCU fitted to the instrument**. The case label does not distinguish an original STM32H7B0 from a GD32H737 replacement. Download its matching sparse `.hex` from the [0.3.1 pre-release](https://github.com/supersnug/OSCBoot/releases/tag/v0.3.1) and use a programmer that supports that MCU's sector geometry.
2. **Check flash access before programming.** On an STM32H7B0 with read protection at Level 1 (for example, `RDP = 0xBB`), SWD cannot read or program internal flash. **Unlocking to Level 0 is required for SWD installation on that unit.** The transition mass-erases internal flash, including the unit's calibration. Make the backup **before unlocking**, while the original factory block is still intact:

   - In [OpenOSC Recovery](https://github.com/bve/OpenOSC/wiki/Recovery), select **BACKUP FACTORY BOOT**. This is an on-device STM32 Recovery option, not an OSCBoot menu item. It reads and verifies the first 128 KiB (`0x08000000–0x0801FFFF`), including calibration.
   - At **BACKUP COMPLETE**, press **MENU** to return to the USB disk. Copy `/openosc/BACKUP/FACTORY_BOOT_08000000.bin` and its `.txt` metadata to your computer. Check that the BIN is 131072 bytes and that its CRC32 matches the metadata.
   - Keep this unit’s verified copy for restoring its factory data after the unlock. The dump covers the factory block, not the Application or all internal flash. If you cannot obtain a verified backup, stop before unlocking; the OSCBoot HEX cannot restore calibration.

   If the STM32 is already at Level 0, skip the unlock and back up its original flash via SWD before writing. Preserve at least `0x08000000–0x0801FFFF` on STM32. On GD32, use the programmer's MCU-specific access checks, preserve `0x08020000–0x0803FFFF`, and check that any Application you intend to keep ends at or below `0x083A0000` exclusive.
3. **Program and verify the sparse HEX.** Now that flash is accessible, erase only sectors containing image records. A mass erase at this step would destroy the factory data. Leave protection, bank and boot settings unchanged during this step. If your programmer cannot erase sparse ranges separately, use the two address-suffixed BINs for the same MCU; program and verify the higher-address segment first and the reset segment at `0x08000000` last, keeping the MCU halted between them.
4. Read back the reserved factory-data sectors and compare them with your backup. Then hold **F1 or F2** and reset. Look for **OSCBoot 0.3.1** above **Based on OpenOSC Recovery v0.24.8**. Install a compatible Application if none is present; an STM32 protection unlock also erased the old Application.

See the [release-specific flash map](https://github.com/supersnug/OSCBoot/blob/v0.3.1/docs/ZT706S_BOOTLOADER.md#flash-ownership-exclusive-end-addresses) for the exact ranges. For background on the replacement hardware, see [OpenOSC's GD32H737 guide](https://github.com/bve/OpenOSC/wiki/Mod-GD32H737-MCU-Replacement).
