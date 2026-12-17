# Porting status

## Current state

- [x] Repository and upstream source limitations documented.
- [x] OpenOrbis DualShock 4 input polling implemented in the native test app.
- [x] Button press/release transition logging added.
- [x] Automated OpenOrbis PKG build script updated to link the Pad library.
- [x] GitHub Actions workflow configured for a Linux self-hosted runner.
- [ ] Linux self-hosted runner connected and labelled `ps4-homebrew`.
- [ ] OpenOrbis toolchain installed and validated on that runner.
- [ ] Controller-input test PKG built successfully.
- [ ] Controller-input test PKG installed and verified on PS4 hardware.
- [ ] Authorized engine implementation available.
- [ ] PS4-specific Source runtime implemented.
- [ ] Single-player Sandbox functionality implemented.

## Current native test scope

The current app initializes `scePad`, opens the first standard controller, polls `OrbisPadData`, and logs button press/release transitions. It is an input diagnostic, not a game. It does not contain Source engine code, GMod Lua integration, graphics, player movement, physics, maps, or gameplay. The source is not yet build-verified.

## Next blocker

The GitHub Actions job needs a Linux self-hosted runner with OpenOrbis installed. The configured workflow currently targets that runner and cannot produce an artifact until one is connected and the toolchain is validated.

## Legal and distribution boundaries

Do not distribute proprietary GMod or Source binaries/assets in this repository. Review upstream licenses before copying or redistributing SDK code. Do not label a generic input-test package as a Garry's Mod release.
