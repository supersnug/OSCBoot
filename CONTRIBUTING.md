# Contributing to OSCBoot

Bug reports, hardware results, documentation corrections and patches are welcome. Please follow the [Code of Conduct](CODE_OF_CONDUCT.md).

## Where to report

| What happened? | Where to go |
| --- | --- |
| The factory `.ZTK` installer failed to back up the unit, expose its USB disk, find the `.obl`, or install it | [OSCBoot Installer issues](https://github.com/supersnug/OSCBoot-Installer/issues) |
| OSCBoot would not start after SWD installation, did not enter the menu with F1/F2, or did not hand off to the Application | [OSCBoot issues](https://github.com/Sarulean/OSCBoot/issues/new/choose) |
| OSCBoot failed to **update itself** using a `.obl` file, including a failure after confirming **REPLACE BOOTLOADER?** | [OSCBoot issues](https://github.com/Sarulean/OSCBoot/issues/new/choose) |
| Another Recovery feature failed: installing an OpenOSC **Application** (`.OSC` or board-tagged `.BIN`), mounting the USB disk, checking the filesystem, or handling calibration | [OpenOSC issues (upstream)](https://github.com/bve/OpenOSC/issues/new/choose) |
| The problem occurs in the running OpenOSC Application | [OpenOSC issues (upstream)](https://github.com/bve/OpenOSC/issues/new/choose) |
| You found a security problem | Use the appropriate **private** channel in the [security policy](SECURITY.md). |

**UPDATE FIRMWARE** handles Application updates; **UPDATE BOOTLOADER** handles OSCBoot self-updates. Use the same distinction for feature requests. Search the relevant tracker first; if a related issue already exists, add your findings there.

## What makes a useful report?

Describe one problem, what you expected, what you saw, and the last step that worked. Include:

- Scope model (ZT-706S or experimental ZT-703S), fitted MCU (STM32H7B0 or GD32H737VMT6), and the **OSCBoot** version from the menu or release. The “Based on OpenOSC Recovery” line is the upstream version.
- Exact image filename, how you installed it, and any error text. For SWD, include the programmer and software; for a self-update, give the old and intended versions.
- Whether the result was observed on hardware or in a host simulation. A photo or log excerpt is useful. **Do not attach a factory dump or calibration backup.** You do not need to repeat a failed flash operation to submit a report.

## Building and checking a patch

Run [PlatformIO](https://platformio.org/) from the repository root:

```sh
pio run                                                  # Both ZT-706S MCU targets
pio run -e zt703s_bootloader -e zt703s_gd32h737_bootloader  # Experimental ZT-703S targets
pio test -e native -e native_zt706s                       # Host tests for USB and update packages
```

For packaging or flash changes, check the [ZT-706S flash map](https://github.com/supersnug/OSCBoot/wiki/Flash-map) and [ZT-703S verification limits](https://github.com/supersnug/OSCBoot/wiki/ZT-703S). Preserve each MCU’s factory-data ranges and reject mismatched packages before erase. The Linux test in `tools/loader_update_test.cpp` exercises the actual installer against simulated flash; it accepts the matching `.obl` followed by other targets’ packages to check rejection.

## Pull requests

Keep each PR focused. In the description, use `Fixes #123` to close an existing **OSCBoot** issue on merge or `Refs #123` to leave it open. If there is no matching issue, open one first. Check the contribution licensing box in the PR template. GitHub verifies both the issue reference and the agreement for PRs to `main`. Repository admins can still push directly for releases and maintenance without creating an issue.

Explain the observable change and list the targets and checks you ran. Distinguish hardware from simulation and mention what was not tested. Documentation-only changes do not need a firmware build. Update the installation or update guide if users need to do something differently.

## Contribution licensing

OSCBoot as a whole is distributed under the [GNU GPL v3](LICENSE). By submitting a new contribution, you agree to license **the original material you contribute** under the [MIT License](https://opensource.org/license/mit). For example, someone can reuse your original code under MIT; that does not give them an MIT license to the rest of OSCBoot.

You retain copyright in your work and must have the rights to contribute it. Identify third-party material and preserve its license and notices. These terms do not change earlier grants.
