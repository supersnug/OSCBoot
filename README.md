# OSCBoot

OSCBoot is a custom bootloader replacement for the ZT-706S oscilloscope multimeter. For first installation on factory STM32 hardware, use [OSCBoot Installer](https://github.com/supersnug/OSCBoot-Installer) through the stock USB updater. [Experimental ZT-703S builds](https://github.com/supersnug/OSCBoot/wiki/ZT-703S) are also available for the original STM32H7B0 and replacement GD32H737VMT6. It can:
* Boot OpenOSC
* Self-update
* Be installed without an SWD programmer
* Open a recovery UI with several options
* Do everything that OpenOSC Recovery can do

[Download OSCBoot (ZT-706S and experimental ZT-703S)](https://github.com/supersnug/OSCBoot/releases/tag/v0.3.1) · [OSCBoot Wiki](https://github.com/supersnug/OSCBoot/wiki)

![OSCBoot v0.3.1 startup splash with the scope trace logo](docs/images/oscboot-splash-v0.3.1.png)

OSCBoot is distributed under the GNU GPL v3 and is based on OpenOSC Recovery.

**Reporting issues:** Report boot, SWD installation and OSCBoot self-update (`.obl`) problems [here](https://github.com/supersnug/OSCBoot/issues/new/choose). Report other Recovery issues, including installing OpenOSC Applications (`.OSC` or `.BIN`), [upstream at OpenOSC](https://github.com/bve/OpenOSC/issues/new/choose).

## Building and installing

Run `pio run` for the two ZT-706S targets. For the experimental ZT-703S targets, run `pio run -e zt703s_bootloader -e zt703s_gd32h737_bootloader`.

**First install on a stock STM32 scope:** follow [Install OSCBoot via USB](https://github.com/supersnug/OSCBoot/wiki/Installation). The guide pairs the installer `.ZTK` with the correct `.obl` for each model.

If OSCBoot already starts, use [UPDATE BOOTLOADER](https://github.com/supersnug/OSCBoot/wiki/Updating). For a GD32 replacement MCU or an unbootable loader, use [SWD installation and repair](https://github.com/supersnug/OSCBoot/wiki/SWD-installation-and-repair). The [OpenOSC Application](https://github.com/bve/OpenOSC) is installed separately.

### Restore the STM32 factory bootloader

First install the matching [0.3.1 `.obl` from `dist/`](dist/) through **UPDATE BOOTLOADER**. Then copy this scope’s 128 KiB `FACTORY_BOOT_08000000.bin` into `/oscboot/UPDATE/` and select it in the same menu. Before offering **RESTORE STOCK BOOTLOADER?**, OSCBoot checks the full file size, Cortex-M vector layout, model-specific factory updater markers and an exact match to the instrument’s protected factory-data tail. These checks recognize a layout, not a particular version or a manufacturer signature. A revision with unfamiliar markers is rejected. The ZT-706S layout was checked against a saved factory backup; ZT-703S recognition remains experimental.

Only the first 112 KiB are restored; the calibration sectors are not erased. The former OSCBoot entry at `0x08020000` is invalidated so the factory loader cannot jump to it. Keep the backup. After restarting, use the factory USB updater to load the installer `.ZTK`. Restoring the loader alone does not restore the stock application. An interrupted flash write can require SWD.

[Contribution guide](CONTRIBUTING.md) · [Code of Conduct](CODE_OF_CONDUCT.md) · [Security policy](SECURITY.md) · [GNU GPL v3](LICENSE). Bundled third-party components retain their own licenses.
