# GMod PS4 Port

**Status: early planning / build infrastructure only. No playable port or PKG exists yet.**

This repository is for investigating a native homebrew port of Garry's Mod to PS4. It is not a repack of the Windows or Linux game.

## Important prerequisites

A real port needs all of the following:

- Authorized access to the Garry's Mod / Source engine code needed for a platform port, plus permission to use it on this target. The public Source SDK is not a substitute for the Garry's Mod source tree.
- A PS4-compatible port of the engine and platform layer. PC binaries and Linux binaries cannot simply be placed in a PS4 package.
- A legally obtained PS4 homebrew toolchain and a build machine configured with it.
- A legitimate way to provide the game's content. This repository will not contain proprietary game binaries or assets.

## Build status

The GitHub Actions workflow is deliberately a **prerequisite check**, not a fake build. It runs on a self-hosted runner labelled `ps4-homebrew` and checks for the required environment. It will not claim to produce a GMod PKG until actual port source and a working toolchain are present.

## Current limitations

The repository currently does not contain the GMod source, an engine port, or PS4 build tools. A successful workflow run at this stage can only validate the runner setup; it cannot create a playable game.

See [PORTING_STATUS.md](docs/PORTING_STATUS.md) for the implementation gates.
