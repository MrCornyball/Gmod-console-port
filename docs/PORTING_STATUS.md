# Porting status

## Current state

- [x] Repository and upstream source limitations documented.
- [x] OpenOrbis DualShock 4 input polling compiled into a native PS4 test package.
- [x] Controller read handling corrected for the positive sample count returned by \`scePadRead\`.
- [x] Hosted GitHub Actions builds and packages both controller and graphics/input diagnostics.
- [x] GitHub Releases can be published automatically from `diagnostic-v*` tags.
- [x] Native VideoOut screen displays controller connection, stick axes, triggers, and button states.
- [ ] Install the graphics/input diagnostic and verify it on real PS4 hardware.
- [ ] Obtain an authorized Source engine runtime and Garry's Mod implementation path.
- [ ] Implement the PS4-specific Source platform layer.
- [ ] Implement single-player Sandbox systems.

## Verified CI build

GitHub Actions run #30 succeeded. It compiled and packaged both:
- \`GMod-PS4-Controller-Input-Test.pkg\`
- \`GMod-PS4-Graphics-Input-Test.pkg\`

The graphics diagnostic uses the OpenOrbis VideoOut CPU-framebuffer sample and the reusable controller input layer. It renders a status screen with stick/trigger bars and button indicators. The packages are test diagnostics, not Garry's Mod. A successful CI build proves compilation and package generation only; neither package has been verified on a physical console yet.

## Real-console test instructions

See [PS4_TESTING.md](PS4_TESTING.md) for the FTP transfer, GoldHEN Package Installer, and expected screen behavior.

## Engine prerequisites

See [ENGINE_PORTING_PREREQUISITES.md](ENGINE_PORTING_PREREQUISITES.md). The Facepunch public repository contains Lua/text/config extensions, not GMod binary sources. Valve's Source SDK 2013 repository contains game code, not a complete standalone Source engine runtime. The project cannot honestly claim GMod gameplay until an authorized engine/runtime path is available.

## Legal and distribution boundaries

Do not distribute proprietary GMod or Source binaries/assets without permission. Review Valve's Source 1 SDK license before using or redistributing SDK code. Do not label a generic input or graphics test package as a Garry's Mod release.


## Package installation issue and correction

The first diagnostic PKGs were built with invalid title IDs `FR3D00001` and `FR3D00002`. PS4 title IDs must use four letters followed by five digits; the embedded digit in `FR3D` made the original IDs invalid. The build scripts now use `TSTP00001` and `TSTP00002`, validate the title-ID pattern before compiling, and run OpenOrbis `PkgTool.Core pkg_validate` on each output package. GitHub Actions run #32 passed both builds and both package validations; its corrected artifacts are the ones to test on hardware. The original artifacts should not be used.
