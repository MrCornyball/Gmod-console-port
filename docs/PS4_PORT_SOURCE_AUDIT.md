# PS4 port: source availability and engineering boundary

## Repository audit

The upstream repositories currently wired into this project do not provide a complete, directly buildable Garry's Mod runtime:

- `Facepunch/garrysmod` is the Garry's Mod Sandbox addon repository. Its current Git tree contains Lua and content/configuration files; the tree audit found no C++ translation units. It does not contain the native GMod client/server engine binaries or their full source.
- `ValveSoftware/source-sdk-2013` contains substantial game and SDK source (including client, server, shared, public, mathlib, and tier libraries), but it does not contain a complete `src/engine` implementation. It is not a drop-in full Source engine build.
- `danielga/sourcesdk-minimal` is a reduced Source SDK code collection useful for developing compatible modules. It is not a runnable Source engine or a GMod engine source release.

## What the current PS4 CI is doing

The build workflow is being narrowed to compile actual SDK components for the OpenOrbis PS4 target:

1. Compile a PS4-target translation unit against Source SDK public headers.
2. Compile the portable Source SDK math library into `libmathlib_ps4.a`.
3. Compile a platform-independent subset of Tier1 into `libtier1_portable_ps4.a`.

These archives are intermediate engine components only. They are not an executable, game, or installable GMod PKG.

## Work still required for a real GMod port

Even after those libraries compile, a runnable native port still needs, at minimum:

- A legally available Source engine runtime/source tree compatible with the GMod branch, or a separately implemented compatible runtime.
- PS4 platform implementations for threading, filesystem, memory, sockets, timing, input, audio, and process/runtime services.
- The renderer/material system and model, BSP, physics, and networking subsystems.
- A compatible GMod client/server layer and its Lua runtime/bindings.
- Linking, packaging, and repeated testing on actual PS4 hardware.

The current public source inputs do not close the first requirement. Work on portable SDK libraries can continue, but the project must not label those libraries or the earlier graphics/input test apps as Garry's Mod.

## Build status

A CI success means only that the specific source component tested by that workflow compiled for the PS4 target. It does not imply the full Source engine or GMod has been ported.
