# Porting status

## Current state

- [x] Repository and upstream source limitations documented.
- [x] Original minimal PS4 smoke-test source added.
- [x] Automated OpenOrbis PKG build script added.
- [x] GitHub Actions workflow configured for a Linux self-hosted runner.
- [ ] Linux self-hosted runner connected and labelled `ps4-homebrew`.
- [ ] OpenOrbis toolchain installed and validated on that runner.
- [ ] Smoke-test PKG built successfully.
- [ ] Smoke-test PKG installed and launched on PS4 hardware.
- [ ] Authorized engine implementation available.
- [ ] PS4-specific Source runtime implemented.
- [ ] Single-player Sandbox functionality implemented.

## Smoke-test scope

The current app is only a minimal native homebrew diagnostic executable. It writes log messages and sleeps in a loop. It does not contain Source engine code, GMod Lua integration, graphics, player movement, physics, maps, or gameplay. Its package is a build-pipeline test only.

## Next blocker

The GitHub Actions job needs a Linux self-hosted runner with OpenOrbis installed. GitHub-hosted runners do not have this PS4 toolchain preinstalled, and this repository does not currently have a connected runner available.

## Legal and distribution boundaries

Do not distribute proprietary GMod or Source binaries/assets in this repository. Review upstream licenses before copying or redistributing SDK code. Do not label a generic smoke-test package as a Garry's Mod release.
