# GMod PS4 Port

**Status: native PS4 controller-input milestone implemented in source; no GMod port or tested PKG yet.**

This repository investigates a native homebrew port of Garry's Mod to PS4. It is not a repack of Windows or Linux game files.

## Current milestone: DualShock 4 input

- [PS4 input test source](src/ps4_smoke_test/main.cpp)
- [Automated package build](scripts/build-ps4-smoke-test.sh)
- [GitHub Actions workflow](.github/workflows/ps4-build.yml)

The current native test initializes the OpenOrbis Pad library, opens the first standard controller, polls it, and logs button press/release transitions. It is an input diagnostic only: it does not render a game scene or contain Source engine/GMod gameplay. The code has not yet been compiled or tested on PS4 hardware.

## Build runner requirements

The workflow currently requires a Linux self-hosted GitHub Actions runner labelled `ps4-homebrew`, with:

- OpenOrbis PS4 toolchain installed and `OO_PS4_TOOLCHAIN` set to its root directory.
- OpenOrbis Linux tools including `PkgTool.Core`, `create-gp4`, and `create-fself`.
- Clang, Clang++, LLD, Make, and the .NET runtime required by the installed packaging tools.

Once the runner is connected, use **Actions → PS4 native smoke-test PKG → Run workflow**. The resulting artifact is named `GMod-PS4-Controller-Input-Test`.

## GMod port prerequisites

A real port still needs authorized access to the required engine implementation, a PS4-compatible Source runtime, platform-specific rendering/input/audio/filesystem/physics work, and a legitimate way to provide game content. The public Source SDK and Facepunch Lua/config repository do not provide a complete native PS4 engine.

See [docs/PORTING_STATUS.md](docs/PORTING_STATUS.md) and [docs/UPSTREAMS_AND_SINGLEPLAYER_SCOPE.md](docs/UPSTREAMS_AND_SINGLEPLAYER_SCOPE.md).
