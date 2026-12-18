# Source SDK integration

The build fetches a pinned revision of Danielga's GMod-compatible Source SDK minimal repository before running the PS4 cross-compile pipeline.

- Upstream: https://github.com/danielga/sourcesdk-minimal
- Pinned commit: `ab7be3ebe52c608bbf7b846f757fe18886b9f305`
- Fetch and compatibility patches: `scripts/prepare-sourcesdk-minimal.sh`, `scripts/patch-sourcesdk-ps4.py`
- PS4 CI: `.github/workflows/ps4-build.yml`

The dependency is fetched into the ephemeral GitHub Actions runner rather than copied into this repository. This keeps upstream licensing and attribution with the upstream project.

## Current PS4 compile gates

1. A Source SDK public-header probe compiles for the OpenOrbis PS4 target.
2. The portable mathlib subset compiles 21 translation units into `libmathlib_ps4.a`.
3. A portable Tier1 subset is being compiled into `libtier1_portable_ps4.a`. It includes utility code such as bit buffers, checksums, string helpers and small containers. Platform/filesystem-dependent units are deferred until their PS4 implementations exist.

The latest CI runs are testing the Tier1 portability fixes. A successful archive build will prove only that this selected library subset compiles; it will not be a runnable game.

## Project direction

The target is now an original, offline-first Source-technology sandbox inspired by Garry's Mod, rather than a claim of a direct Garry's Mod port. The planned gameplay systems are:

- A spawn menu and prop spawning.
- Physics interaction: grab, move, rotate, freeze and remove props.
- A small initial weapon set, beginning with a physics/tool interaction weapon.
- Basic friendly and hostile NPCs.
- Map loading and player spawn points.
- A Lua-oriented addon interface for scripts and custom content.

These features depend on a functioning compatible engine/runtime. The public SDK repositories wired into CI do not include a complete Source engine runtime. The project still needs a legally usable compatible runtime or a separately implemented engine, plus PS4 implementations for graphics, input, audio, filesystem, threading, memory, timing and other platform services.

## Next engineering gates

1. Finish the Tier1 portable archive and keep the CI output reproducible.
2. Inventory which additional SDK modules can compile without desktop platform dependencies.
3. Define and implement the PS4 platform abstraction and a real engine/runtime path.
4. Only after a real runtime exists, implement sandbox gameplay systems and package a testable build.

No current SDK archive should be described as an executable, playable sandbox, or installable game PKG.
