# Porting status

## Current state

- [x] Repository inspected.
- [x] Build prerequisites and non-goals documented.
- [x] Automated prerequisite-check workflow scaffolded.
- [ ] Authorized Garry's Mod / engine source available to the project.
- [ ] PS4-specific engine and platform layer implemented.
- [ ] PS4 homebrew toolchain configured on a self-hosted runner.
- [ ] Native PS4 build validated on hardware.
- [ ] PKG packaging and installation tested.

## Why this is not a simple conversion

Garry's Mod is built on the Source engine. The public Source SDK 2013 is not the complete Garry's Mod source tree, and a Windows/Linux build is not a PS4 executable. The port needs substantial platform-specific engine work, input/audio/rendering/filesystem integration, and compatibility work.

## Build safety

Do not distribute proprietary game binaries or assets in this repository. Supply authorized source and content through a private, appropriately licensed build environment. Do not mark a sample homebrew app as a GMod port.

## Next required inputs

1. Authorized source tree for the engine/Garry's Mod components that may legally be ported.
2. PS4 toolchain installed on a self-hosted runner.
3. A PS4 test console and a way to deploy a test package.

Until those exist, CI must stop at prerequisite validation and must not publish a misleading PKG release.
