# gm_construct BSP intake profile

Status: inspected locally from the user-supplied `gm_construct.bsp`. The binary map has **not** been committed to this repository; this profile records the inspection results only.

## File and format

- Filename: `gm_construct.bsp`
- Size: 36,735,656 bytes (about 36.7 MB)
- BSP identifier: `VBSP`
- BSP version: 20
- Map revision: 1765
- Entity lump: 196,915 bytes
- Embedded pakfile: 3,784,681 bytes; ZIP integrity test passed.
- World bounds from worldspawn: mins `-5640 -4576 -960`, maxs `2168 6464 2976`.
- Sky name: `painted`.

This is a Source-family BSP, but the version number alone does not prove compatibility with our eventual runtime. The file contains additional populated lumps beyond the basic geometry and entity data; their formats must be checked before we depend on them.

## Entity inventory

The entity lump contains 1,227 classname entries across 35 distinct classnames. Notable counts:

| Class | Count |
|---|---:|
| info_node | 815 |
| light | 108 |
| info_node_air_hint | 76 |
| info_player_start | 33 |
| light_spot | 28 |
| info_node_hint | 24 |
| infodecal | 19 |
| env_soundscape | 19 |
| info_hint | 16 |
| info_node_climb | 15 |
| path_track | 14 |
| path_corner | 8 |
| info_node_air | 8 |
| func_brush | 6 |
| prop_dynamic | 5 |
| prop_physics | 4 |
| lua_run | 2 |

There are 33 `info_player_start` entities. Example spawn origin: `704 132 -143` (angles `0 180 0`).

The entity lump also contains GMod-specific keyvalues such as `gmod_allowtools` and `gmod_allowphysgun`, plus two `lua_run` entities. These need explicit compatibility decisions; do not execute arbitrary map Lua as part of map loading.

## Embedded assets

The BSP pakfile contains 599 entries, totaling 3,696,455 uncompressed bytes:

- 364 `.vhv` files
- 179 `.vmt` material definitions
- 56 `.vtf` texture files

The ZIP integrity check succeeded. The runtime will need a VMT/VTF-compatible asset path or a conversion pipeline, and it must determine how to use or replace the embedded VHV lighting data.

## Initial implementation implications

1. Keep this map as the first real-world BSP compatibility target.
2. Build a read-only BSP inspection/parser stage first: header, lump directory, entities, pakfile, geometry, and collision data.
3. Validate every lump's bounds and record format before parsing; reject malformed offsets and lengths.
4. Extract player spawn transforms from `info_player_start`.
5. Implement safe handling for core world geometry and collision before attempting lighting, overlays, displacements, or prop entities.
6. Treat unknown entities as inert metadata initially. Add explicit implementations for supported classes over time.
7. Never execute `lua_run` or other embedded script entities automatically.

## Important limitation

This file is a map asset, not an engine. It does not supply the Source engine runtime, renderer, player controller, physics implementation, or GMod gameplay layer. The repository's current CI still only cross-compiles selected Source SDK components; it does not yet load this BSP or produce a playable game/PKG.
