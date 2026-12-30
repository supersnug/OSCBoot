# Install via SWD

For the ZT-703S, read the [experimental ZT-703S guide](https://github.com/supersnug/OSCBoot/blob/v0.3.0/docs/ZT703S_BOOTLOADER.md) before selecting an image. Use this procedure for a ZT-706S first installation or to restore OSCBoot after an interrupted self-update. If OSCBoot already starts, use [Updating](Updating.md) instead.

1. Identify the **MCU fitted to the instrument**. The case label does not distinguish an original STM32H7B0 from a GD32H737 replacement. Download its `.hex` from the [0.3.0 pre-release](https://github.com/supersnug/OSCBoot/releases/tag/v0.3.0). Use a programmer that supports that MCU's sector geometry with its existing security settings.
2. Halt the MCU and back up its original flash. Keep a verified copy of **this unit's** factory data. On STM32, preserve the entire first 128 KiB (`0x08000000–0x0801FFFF`). On GD32, preserve `0x08020000–0x0803FFFF`; an existing Application must end at or below `0x083A0000` exclusive to coexist with OSCBoot.
3. Program and verify the sparse HEX. Erase **only** sectors containing image records: the unwritten gap can contain factory calibration or Application code. Do not mass erase, change option bytes, or switch banks. If your programmer cannot erase sparse ranges separately, use the two address-suffixed BINs for the same MCU; program and verify the higher-address segment first and the reset segment at `0x08000000` last, keeping the MCU halted between them.
4. Compare the protected factory sectors against your backup. Then hold **F1 or F2** and reset. Look for **OSCBoot 0.3.0** above **Based on OpenOSC Recovery v0.24.7**. Install a compatible Application if none is present.

See the [release-specific flash map](https://github.com/supersnug/OSCBoot/blob/v0.3.0/docs/ZT706S_BOOTLOADER.md#flash-ownership-exclusive-end-addresses) for the exact ranges. For background on the replacement hardware, see [OpenOSC's GD32H737 guide](https://github.com/bve/OpenOSC/wiki/Mod-GD32H737-MCU-Replacement).
