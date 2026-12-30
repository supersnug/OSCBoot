# OSCBoot

This wiki covers **OSCBoot 0.3.1**.

![OSCBoot startup splash, shown on v0.2.0](../images/oscboot-splash.png)

The version beneath the logo identifies the installed bootloader.

OSCBoot starts the OpenOSC Application on the ZT-706S and, experimentally, the ZT-703S. Hold **F1 or F2** during reset to open its recovery menu. This pre-release is based on **OpenOSC Recovery v0.24.8**. The two version numbers identify different projects.

| What do you want to do? | Start here |
|---|---|
| Replace the stock loader, or bring back a scope after an interrupted loader update | [Install via SWD](Installation.md) |
| Install an OpenOSC Application or update OSCBoot itself | [Update from the device](Updating.md) |
| Identify a rejected file, blank display or SWD error | [Troubleshooting](Troubleshooting.md) |

[Download OSCBoot 0.3.1](https://github.com/supersnug/OSCBoot/releases/tag/v0.3.1). Choose your scope model and MCU: **STM32H7B0** for the original MCU or **GD32H737** for the replacement. [ZT-703S support remains experimental](https://github.com/supersnug/OSCBoot/blob/v0.3.1/docs/ZT703S_BOOTLOADER.md).

### New in 0.3.0

In **SETTINGS**, choose the splash duration (off, 1, 2, 3 or 5 seconds), whether reset starts the Application or Recovery, and a short or detailed fault notice. Use the arrows to edit, **MENU** to save or **F4** to discard. The defaults are a one-second splash, Application startup and a short notice. Preferences live in `/oscboot/SETTINGS` and survive updates; formatting the external disk resets them.

You can also choose whether to delete an update file or restart after installing it. See [Updating](Updating.md) for these choices and the correct `.obl` folder when upgrading from 0.2.x.

### OpenOSC's own guides

- [Recovery](https://github.com/bve/OpenOSC/wiki/Recovery) explains the upstream recovery menu and disk tools.
- [Calibration](https://github.com/bve/OpenOSC/wiki/Calibration) and [Files on the Device](https://github.com/bve/OpenOSC/wiki/Files-on-the-Device) explain the calibration records and the OpenOSC filesystem.
- [Updating OpenOSC](https://github.com/bve/OpenOSC/wiki/Updating) covers upstream Application updates. Use OSCBoot's installation guide for the bootloader itself; OSCBoot does not use a `.ZTK` Recovery image.
