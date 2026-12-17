# GMod PS4 Port

**Status: native PS4 diagnostics are being rebuilt after correcting invalid package title IDs; no Garry's Mod gameplay port exists yet.**

This repository investigates a native homebrew port of Garry's Mod to PS4. It is not a repack of Windows or Linux game files.

## Current native milestone

The hosted GitHub Actions workflow builds two OpenOrbis diagnostic packages:

- **GMod-PS4-Graphics-Input-Test** — draws a native VideoOut status screen with controller connection, stick/trigger bars, and button indicators.
- **GMod-PS4-Controller-Input-Test** — logs DualShock 4 button transitions and analog input.

The previous packages were rejected by the console because their title IDs were malformed. The build scripts now use valid four-letter/five-digit IDs and run `PkgTool.Core pkg_validate`; see [the corrected build](https://github.com/MrCornyball/Gmod-console-port/actions/runs/49976147717) for the new artifacts. The corrected packages still need physical-console testing and are not Garry's Mod.

See [PS4_TESTING.md](docs/PS4_TESTING.md) for installation and verification steps.

## Automated build

The workflow runs on GitHub-hosted Ubuntu runners. It downloads OpenOrbis v0.5.4, builds both native diagnostic apps, creates PKGs, and uploads them as workflow artifacts. No self-hosted runner or manual compilation is required for these test packages. Pushing a tag named `diagnostic-v*` also creates a GitHub Release containing both diagnostic PKGs; these are diagnostic releases, not GMod releases.

## GMod port prerequisites

A real port still needs an authorized Source engine runtime and Garry's Mod implementation path, plus PS4-specific rendering, input, audio, filesystem, physics, Lua, and game-system work. The public Facepunch repository contains Lua/text/config extensions, not GMod binary sources. Valve's Source SDK 2013 repository is not a complete standalone Source engine runtime.

See [docs/PORTING_STATUS.md](docs/PORTING_STATUS.md), [docs/ENGINE_PORTING_PREREQUISITES.md](docs/ENGINE_PORTING_PREREQUISITES.md), and [docs/UPSTREAMS_AND_SINGLEPLAYER_SCOPE.md](docs/UPSTREAMS_AND_SINGLEPLAYER_SCOPE.md).
