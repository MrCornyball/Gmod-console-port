# Porting status

## Current state

- [x] Repository and upstream source limitations documented.
- [x] OpenOrbis DualShock 4 input polling compiled into a native PS4 test package.
- [x] Controller read handling corrected for the positive sample count returned by `scePadRead`.
- [x] Hosted GitHub Actions builds and packages controller, graphics/input, and software 3D scene tests.
- [x] GitHub Releases can be published automatically from `diagnostic-v*` tags.
- [x] Native VideoOut screen displays controller connection, stick axes, triggers, and button states.
- [x] Both corrected diagnostic PKGs installed and ran successfully on a physical PS4, confirmed by the project tester on 2026-12-17.
- [ ] Obtain an authorized Source engine runtime and Garry's Mod implementation path.
- [x] Add a project-owned CPU software 3D renderer prototype with depth buffering and controller-driven rotation; CI build #38 succeeded, awaiting its first physical-console test.
- [ ] Implement the PS4-specific Source platform layer.
- [ ] Bring up a Source-derived runtime and render an engine-owned test scene.
- [ ] Implement offline single-player Sandbox systems.

## Hardware validation

The tester confirmed on 2026-12-17 that both corrected diagnostic applications work on the physical PS4. This verifies the current OpenOrbis package pipeline, package installation, native application startup, and the tested graphics/controller diagnostic paths. It does not verify a Source engine runtime or Garry's Mod gameplay.

## Verified CI build

GitHub Actions run #32 built both:
- `GMod-PS4-Controller-Input-Test.pkg`
- `GMod-PS4-Graphics-Input-Test.pkg`

Both output packages passed OpenOrbis `PkgTool.Core pkg_validate`. The graphics diagnostic uses the OpenOrbis VideoOut CPU-framebuffer sample and the reusable controller input layer. It renders a status screen with stick/trigger bars and button indicators. These are native diagnostic apps, not Garry's Mod.

## Next engineering gate

The next testable milestone is the new project-owned software 3D scene package. It rasterizes a rotating cube into the native VideoOut framebuffer with a per-pixel depth buffer. This is a renderer prototype, not a claim that Source Engine is running. The next major gate remains an authorized Source runtime and the real PS4 platform layer. Before that work can become a real GMod port, the project still needs a legally authorized Source engine runtime and a supported path to the Garry's Mod-specific implementation.

See [ENGINE_PORTING_PREREQUISITES.md](ENGINE_PORTING_PREREQUISITES.md) and [UPSTREAMS_AND_SINGLEPLAYER_SCOPE.md](UPSTREAMS_AND_SINGLEPLAYER_SCOPE.md). The Facepunch public repository contains Lua/text/config extensions, not GMod binary sources. Valve's Source SDK 2013 repository contains game code, not a complete standalone Source engine runtime.

## Legal and distribution boundaries

Do not distribute proprietary GMod or Source binaries/assets without permission. Review Valve's Source 1 SDK license before using or redistributing SDK code. Do not label a generic input or graphics test package as a Garry's Mod release.

## Package installation issue and correction

The first diagnostic PKGs were built with invalid title IDs `FR3D00001` and `FR3D00002`. PS4 title IDs must use four letters followed by five digits; the embedded digit in `FR3D` made the original IDs invalid. The build scripts now use `TSTP00001` and `TSTP00002`, validate the title-ID pattern before compiling, and run OpenOrbis `PkgTool.Core pkg_validate` on each output package. GitHub Actions run #32 passed both builds and both package validations. The tester subsequently confirmed both corrected apps install and run on a physical console; the original artifacts should not be used.


## Software 3D scene prototype

`src/ps4_scene_test/main.cpp` adds a minimal CPU renderer: 3D vertex rotation, perspective projection, filled-triangle rasterization, and a depth buffer. The right stick can influence rotation when a controller is available; automatic rotation works without one. The workflow now builds this as `TSTP00003` and validates the PKG. It is a technical stepping stone, not a Source renderer, map loader, or GMod build.
