# Source engine feasibility and prerequisites

## What the public repositories actually contain

- Facepunch's public \`garrysmod\` repository describes itself as the Lua, text, and config extensions for Garry's Mod. Its README explicitly says the binary sources are not public.
- Valve's \`source-sdk-2013\` repository contains the game code for Half-Life 2, Half-Life 2: Deathmatch, and Team Fortress 2. It is not a complete, standalone Source engine source tree. Its documented build process depends on the Source SDK 2013 Multiplayer installation and desktop Windows/Linux toolchains.
- The Source SDK 2013 license is Valve's custom Source 1 SDK license, not a general-purpose permissive open-source license. It limits the permitted use and distribution of SDK code and modified games. Any use or redistribution must be reviewed against the actual license terms.

## Consequence for this project

The successful OpenOrbis build proves that this repository can compile and package a small native PS4 application. It does not supply the missing Source engine runtime or the proprietary Garry's Mod client/server implementation.

A real native GMod port needs, at minimum:

1. A legally authorized Source engine implementation/source base that can be ported to the PS4.
2. Access and permission for the Garry's Mod-specific binary implementation, or an agreement with its rights holder for a supported alternative.
3. A PS4 platform layer for process startup, threads, synchronization, filesystem, sockets, input, video, audio, memory, and platform services.
4. Ported renderer/material system, model and BSP loading, physics, Lua runtime integration, and game systems.
5. A repeatable CI build and on-console testing loop.

The public repositories supplied so far do not meet prerequisites 1 and 2. Do not substitute a different engine and call it a GMod port; that would be a separate game/compatibility project.

## Practical next step

Continue validating the PS4 graphics/input layer with the diagnostic PKG. In parallel, the project needs an explicit rights-holder-approved engine/source path before any honest GMod gameplay milestone can be claimed. No proprietary game binaries or assets should be copied into this repository or packaged without authorization.
