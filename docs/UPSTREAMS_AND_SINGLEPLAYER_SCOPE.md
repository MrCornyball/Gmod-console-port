# Upstream sources and first playable milestone

## Upstream repositories

- Valve Source SDK 2013: https://github.com/ValveSoftware/source-sdk-2013
- Facepunch Garry's Mod Lua/config repository: https://github.com/Facepunch/garrysmod

These repositories are separate upstream projects. This project records their URLs rather than copying their contents into this repository. Before vendoring or redistributing any upstream files, review and preserve the applicable license and third-party notices.

## What each upstream provides

### Valve Source SDK 2013

Valve's README says this repository contains game code for Half-Life 2, HL2: Deathmatch and Team Fortress 2. Its published build instructions cover Windows and Linux. It is a useful Source 1 reference/base for investigation, but it is not a PS4 port and does not by itself provide a PS4 executable.

The Source 1 SDK license states that SDK use and distribution are subject to its terms, including non-commercial use and conditions for redistributing SDK portions. Review the current upstream LICENSE before any distribution.

### Facepunch Garry's Mod

Facepunch's README says this repository contains Lua, text and config extensions for Garry's Mod, and that binary sources are not public and are derived from Source SDK. Therefore, this repository is useful for understanding the GMod game layer, but it is not the missing engine/binary source needed to create a native PS4 port.

## First target: offline single-player Sandbox

Keep the first milestone deliberately small:

1. Boot a legally built PS4 homebrew test executable.
2. Initialize a minimal Source-derived runtime on PS4 (not yet available).
3. Render a test scene and support controller input.
4. Load a minimal offline map and player movement.
5. Add the GMod Lua/game layer only after a compatible engine runtime exists.
6. Add Sandbox tools/entities and save/load support.
7. Consider networking only after stable single-player functionality.

This order avoids spending time on multiplayer before rendering, input, physics, filesystem and scripting work.

## Not included

- No proprietary GMod or Source binaries/assets.
- No claim that the public Source SDK is the complete GMod engine source.
- No automatic repackaging of PC/Linux files into a PS4 PKG.
- No fake PKG release while the native runtime is missing.

## Current blocker

A native PS4 Source runtime and authorized engine implementation are still required. The public repositories linked above do not remove that requirement.
