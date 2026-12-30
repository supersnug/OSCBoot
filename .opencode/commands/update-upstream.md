---
description: Update OSCBoot to the latest OpenOSC release and determine whether hardware testing is needed
---

Update OSCBoot against the latest released OpenOSC version. `VERSION` identifies the upstream Recovery base; `OSCBOOT_VERSION` identifies this project. Advance them independently.

### Establish the baseline

1. Record the starting OSCBoot commit, its release and both version files. Resolve the current upstream base and the latest upstream release tag to exact OpenOSC commits. Use a released version, not the tip of an unreleased branch. If already current, report that and stop without creating another patch. If the base or release cannot be identified reliably, stop rather than guess.
2. Compare the upstream releases before editing anything. If integration is needed, use a separate local worktree from the starting OSCBoot commit. Preserve existing OSCBoot changes, flash layouts, supported targets and the user's working tree. Never reset the user's checkout, overwrite an existing release, or include unrelated work in a release.

### Decide what reaches OSCBoot

Compare the two **upstream** commits, then check the delta against what OSCBoot actually builds and uses. Look beyond the Recovery directory: include shared drivers, storage, USB, startup and interrupts, board-specific branches, linker scripts, generated inputs, dependencies and packaging. Account for renamed files and for code already adapted or present in OSCBoot. Review the effective change for all four model/MCU combinations. Summarize the relevant changes and why the rest do not affect them.

### A. No effective change: stop

Report which upstream release was checked and why none of its changes affect OSCBoot. Leave both version files, source, artifacts, wiki, tags and releases unchanged. Do not create a commit or an attribution-only release.

### B. Used code changed: prepare a candidate and wait

- Keep the new upstream base in `VERSION` and integrate the relevant changes with OSCBoot's own behavior. Remove unused files and functions from the resulting bootloader/Recovery tree. Verify non-use across **all** targets, host tests, build tools, generated references, weak handlers and linker-retained entry points; absence from a single build or text search is not enough.
- Increment the existing **OSCBoot** version: patch for compatible fixes or small maintenance changes; minor (reset patch to zero) for new Recovery capabilities or substantial behavior changes. Explain the choice based on the effective changes, not upstream's version number.
- Build and validate the candidate. Provide local `.obl` paths, their digests, a change summary and specific hardware checks for the affected behavior. **Stop before pushing release changes, tagging, publishing assets or updating the live wiki.** Resume publication only after the user confirms testing of this exact candidate; a firmware change after testing requires a new candidate.

### Validate the changed candidate

Clean-build ZT-703S and ZT-706S for both STM32H7B0 and GD32H737. Run the repository's native and Python tests and the simulated installer against matching and wrong-target packages. Verify the board IDs, both version strings, integrity records and agreement between each `.obl`, sparse HEX and addressed BIN pair. Report failures; do not publish a failed or incomplete build.
