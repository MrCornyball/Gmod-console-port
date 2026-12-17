# Source SDK integration

The build now fetches a pinned revision of Danielga's GMod-compatible Source SDK minimal repository before running the PS4 build pipeline.

- Upstream: https://github.com/danielga/sourcesdk-minimal
- Pinned commit: `ab7be3ebe52c608bbf7b846f757fe18886b9f305`
- Fetch script: `scripts/prepare-sourcesdk-minimal.sh`
- CI entry: `.github/workflows/ps4-build.yml`

The dependency is fetched into the ephemeral GitHub Actions runner, not copied into this repository. This keeps the upstream license and attribution with the upstream project and avoids silently maintaining a stale fork.

## What this does and does not do

This is the first dependency integration step. It makes the SDK revision reproducible and checks that its major component directories are present. It does **not** yet compile or link Source SDK libraries for PS4.

The upstream Premake scripts describe SDK package dependencies and link against platform libraries such as tier0, tier1, vstdlib, and engine. They also contain desktop-oriented assumptions (including Linux 32-bit library paths). A PS4 build needs a dedicated OpenOrbis platform configuration and replacements for unavailable platform libraries before these targets can be linked.

Next engineering gate: compile a small PS4-targeted SDK compatibility probe against the pinned public headers, then bring up portable libraries (starting with mathlib and tier1) before attempting engine subsystems. This SDK is not a complete runnable GMod engine; proprietary/runtime components and authorized GMod integration are still separate requirements.
