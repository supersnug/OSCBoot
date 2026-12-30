# OSCBoot for the ZT-703S (experimental)

These builds use OpenOSC's ZT-703S board configuration, including the PC10 power key and `0x1600` power-hold setting at boot. Neither build has been tested on a ZT-703S. No factory dump was used to verify the flash layout for this port.

| MCU fitted to the ZT-703S | First install or repair (SWD) | Update an existing OSCBoot from its menu |
|---|---|---|
| Original STM32H7B0 | [STM32 HEX](../dist/OSCBoot-ZT703S-STM32H7B0.hex) | [STM32 OBL](../dist/OSCBoot-ZT703S-STM32H7B0.obl) |
| Replacement GD32H737VMT6 | [GD32 HEX](../dist/OSCBoot-ZT703S-GD32H737.hex) | [GD32 OBL](../dist/OSCBoot-ZT703S-GD32H737.obl) |

In the [v0.3.1 release assets](https://github.com/supersnug/OSCBoot/releases/tag/v0.3.1), choose a file labeled **Experimental** with **ZT703S** and the matching MCU in its name. The `.obl` installer checks both identifiers before erasing anything. An SWD programmer does not perform this check.

## Build and verification

Build both experimental targets with:

```sh
pio run -e zt703s_bootloader -e zt703s_gd32h737_bootloader
```

Each target produces a sparse HEX, two address-suffixed BIN segments and an OBL package in `.pio/build/<environment>/`. The Linux flash simulation accepted each target's own package and rejected the three other model/MCU combinations before any erase. It also exercised interrupted writes. This does not establish cold boot, power hold, LCD, USB or flash geometry on a physical unit.

## Before first installation

Keep a verified, restorable backup of **your own unit’s** factory data before replacing its factory loader. On a read-protected STM32, obtain that backup before the required SWD unlock; the unlock itself erases internal flash. Confirm its erase geometry and factory-data locations against the [flash ranges assumed by OSCBoot](ZT706S_BOOTLOADER.md#flash-ownership-exclusive-end-addresses). On STM32 the build excludes `0x0801C000–0x0801FFFF` from loader writes; on GD32 it excludes `0x08020000–0x0803FFFF` and reserves `0x083A0000–0x083BFFFF` for the loader, which must not overlap the installed Application. If you cannot confirm those assumptions or make a backup, defer installation.

Once verified, use sparse sector erase as described in the [SWD procedure](ZT706S_BOOTLOADER.md#swd-installation-or-repair), with the **ZT703S HEX from the table above**. Hold **F1 or F2** at reset for the menu; use an OpenOSC Application built for the same ZT-703S and MCU.
