# OpenOSC

This wiki covers **OSCBoot 0.2.0 (pre-release)**.

OSCBoot starts the OpenOSC Application on the ZT-706S and, experimentally, the ZT-703S. Hold **F1 or F2** during reset to open its recovery menu. This pre-release is based on **OpenOSC Recovery v0.24.7**. The two version numbers identify different projects.

| What do you want to do? | Start here |
|---|---|
| Replace the stock loader, or bring back a scope after an interrupted loader update | [Install via SWD](Installation.md) |
| Install an OpenOSC Application or update OSCBoot itself | [Update from the device](Updating.md) |
| Identify a rejected file, blank display or SWD error | [Troubleshooting](Troubleshooting.md) |

[Download OSCBoot 0.2.0](https://github.com/Sarulean/OSCBoot/releases/tag/v0.2.0). Select the files for your scope model first; see the [experimental ZT-703S guide](https://github.com/Sarulean/OSCBoot/blob/v0.2.0/docs/ZT703S_BOOTLOADER.md) for its verification limits. Choose **STM32H7B0** for the original MCU or **GD32H737** for the replacement. All four builds have build and simulated-flash test coverage; none has been flashed or tested on hardware for this release.

### OpenOSC's own guides

- [Recovery](https://github.com/bve/OpenOSC/wiki/Recovery) explains the upstream recovery menu and disk tools.
- [Calibration](https://github.com/bve/OpenOSC/wiki/Calibration) and [Files on the Device](https://github.com/bve/OpenOSC/wiki/Files-on-the-Device) explain the calibration records and the OpenOSC filesystem.
- [Updating OpenOSC](https://github.com/bve/OpenOSC/wiki/Updating) covers upstream Application updates. Use OSCBoot's installation guide for the bootloader itself; OSCBoot does not use a `.ZTK` Recovery image.
