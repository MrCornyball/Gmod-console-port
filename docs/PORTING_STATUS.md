# Porting status

## Current state

- [x] Repository and upstream source limitations documented.
- [x] OpenOrbis DualShock 4 input polling implemented in the native test app.
- [x] Button press/release transition logging added.
- [x] Automated OpenOrbis PKG build script prepared around the upstream hello_world sample.
- [x] GitHub Actions moved to a hosted Ubuntu runner; no user-managed build machine is required.
- [x] OpenOrbis release archive layout identified: the SDK files are nested under `OpenOrbis/PS4Toolchain/`.
- [ ] Hosted CI successfully builds the controller-input test PKG.
- [ ] Controller-input test PKG installed and verified on real PS4 hardware.
- [ ] Native PS4 graphics and controller test implemented.
- [ ] Authorized engine implementation available.
- [ ] PS4-specific Source runtime implemented.
- [ ] Single-player Sandbox functionality implemented.

## Current native test scope

The current app initializes `scePad`, opens the first standard controller, polls `OrbisPadData`, and logs button press/release transitions. It is an input diagnostic, not a game. It does not contain Source engine code, GMod Lua integration, graphics, player movement, physics, maps, or gameplay. The source is not yet build-verified.

## Build pipeline

GitHub Actions downloads the OpenOrbis v0.5.4 Linux toolchain and builds on Ubuntu 22.04. The archive is nested under `OpenOrbis/PS4Toolchain/`; the workflow strips those two path components when extracting so that `OO_PS4_TOOLCHAIN/bin/linux` and the SDK headers/libraries are at the expected root. The current CI run is validating this extraction and the first native package build.

## Next milestones

1. Get a verified controller-input PKG through CI.
2. Install and test it on a real GoldHEN-enabled PS4.
3. Add a minimal native graphics screen and live controller visualization.
4. Establish a legal, technically viable Source-engine runtime path before attempting GMod gameplay.

## Legal and distribution boundaries

Do not distribute proprietary GMod or Source binaries/assets in this repository. Review upstream licenses before copying or redistributing SDK code. Do not label a generic input-test package as a Garry's Mod release.
