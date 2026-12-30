# Internal flash map

Choose the column for the MCU fitted to your instrument. Addresses are hexadecimal. Each range includes its start address and **excludes its end address**.

| Region | STM32H7B0 | GD32H737 |
|---|---|---|
| OSCBoot, reset segment | `0x08000000` to `0x0801C000` | `0x08000000` to `0x08020000` |
| Factory data (excluded from OSCBoot writes) | `0x0801C000` to `0x08020000` | `0x08020000` to `0x08040000` |
| OSCBoot, second segment | `0x08020000` to `0x08040000` | `0x083A0000` to `0x083C0000` |
| Application header | `0x08040000` | `0x08040000` |
| Application vector table | `0x08040400` | `0x08040400` |
| Application end limit (exclusive) | `0x08200000` | `0x083A0000` |

The two OSCBoot segments are not contiguous. On GD32, the Application sits between the factory data and the second OSCBoot segment. When programming the sparse HEX, erase only sectors containing image records; erasing the entire span between segments would also erase data outside OSCBoot.

The STM32 map uses the ZT-706S/OpenOSC layout beyond the MCU’s nominal 128 KiB. The experimental ZT-703S builds assume the same ranges for the corresponding MCU.

See [Install via SWD](Installation.md) for backup, protection and programming instructions.
