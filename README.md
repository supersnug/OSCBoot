# OSCBoot

OSCBoot is a custom bootloader replacement for the ZT-706S oscilloscope multimeter, installed with SWD. [Experimental ZT-703S builds](docs/ZT703S_BOOTLOADER.md) are also available for the original STM32H7B0 and replacement GD32H737VMT6. It can:
* Boot OpenOSC
* Self-update without needing another SWD flash
* Open a recovery UI with several options
* Do everything that OpenOSC Recovery can do

[Download OSCBoot (ZT-706S and experimental ZT-703S)](https://github.com/supersnug/OSCBoot/releases/tag/v0.3.1) · [OSCBoot Wiki](https://github.com/supersnug/OSCBoot/wiki) · [Browse the guides in this repository](docs/wiki/Home.md)

![OSCBoot startup splash with the scope trace logo and version number, shown on v0.2.0](docs/images/oscboot-splash.png)

OSCBoot is distributed under the GNU GPL v3 and is based on OpenOSC Recovery.

**Reporting issues:** Report boot, SWD installation and OSCBoot self-update (`.obl`) problems [here](https://github.com/supersnug/OSCBoot/issues/new/choose). Report other Recovery issues, including installing OpenOSC Applications (`.OSC` or `.BIN`), [upstream at OpenOSC](https://github.com/bve/OpenOSC/issues/new/choose).

## Building and installing

Run `pio run` for the two ZT-706S targets. For the experimental ZT-703S targets, run `pio run -e zt703s_bootloader -e zt703s_gd32h737_bootloader`.

Choose the files for both your scope model and MCU. Use the sparse `.hex` for SWD installation and `.obl` for a bootloader self-update. See the [ZT-706S installation guide](docs/ZT706S_BOOTLOADER.md) or [experimental ZT-703S guide](docs/ZT703S_BOOTLOADER.md) for flash ranges and hardware verification limits. The [OpenOSC Application](https://github.com/bve/OpenOSC) is built and distributed separately.

[Contribution guide](CONTRIBUTING.md) · [Code of Conduct](CODE_OF_CONDUCT.md) · [Security policy](SECURITY.md) · [GNU GPL v3](LICENSE). Bundled third-party components retain their own licenses.
