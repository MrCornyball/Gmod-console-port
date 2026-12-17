# Porting status

## Current state

- [x] Repository and upstream source limitations documented.
- [x] OpenOrbis DualShock 4 input polling compiled into a native PS4 test package.
- [x] Automated hosted GitHub Actions build produces a controller-input PKG.
- [x] OpenOrbis graphics sample inspected and adapted into a native VideoOut/controller diagnostic.
- [ ] Graphics/controller diagnostic package compiles and uploads in CI.
- [ ] Install either diagnostic package and verify it on real PS4 hardware.
- [ ] Choose and validate a legally distributable Source engine code/runtime base.
- [ ] Implement PS4-specific Source platform layer.
- [ ] Implement the single-player Sandbox path (renderer, input, filesystem, VPhysics, Lua and game systems).

## Verified build

GitHub Actions run #20 successfully compiled and packaged \`GMod-PS4-Controller-Input-Test.pkg\` using OpenOrbis v0.5.4. The package is a diagnostic executable, not Garry's Mod. It initializes the standard controller API and logs button transitions and analog input. A successful CI build proves compilation and packaging only; it does not prove installation or runtime behavior on a console.

## Native graphics diagnostic in progress

The next test app adapts the OpenOrbis CPU-framebuffer graphics sample. It draws a basic status screen, left/right stick bars, trigger bars, and controller-button indicators using VideoOut and the reusable PS4 input layer. GitHub Actions now builds both diagnostic packages. The graphics build must pass CI and then be tested on hardware before it can be treated as verified.

## Technical scope and constraints

The current repository does not contain the Source engine, Garry's Mod binaries, gameplay, maps, physics, or Lua runtime. Facepunch's public Garry's Mod repository is not a complete distributable Source engine source tree. The public Source SDK 2013 codebase targets desktop platforms and is not a ready-made PS4 engine port. A real port requires an authorized engine source/runtime path and substantial PS4 platform work. Do not distribute proprietary GMod/Source binaries or assets without permission.

## Next milestones

1. Build and install the native graphics/input diagnostic on the PS4.
2. Verify controller mapping and VideoOut behavior on the console.
3. Establish the engine source and licensing path.
4. Bring up a minimal Source runtime/platform layer on PS4 before implementing Sandbox.
