# Source BSP reader

The first BSP milestone is a defensive, read-only parser for Source BSP version 20.

Implemented:
- Validates the `VBSP` signature, version, complete 64-entry lump directory, signed offsets, lengths, and header overlap.
- Reads the entity lump without executing embedded scripts.
- Extracts `info_player_start` origins and optional angles.
- Reads the vertex lump (12-byte XYZ float records) and rejects non-finite coordinates.
- Provides a small host-side inspector for file metadata, parsed vertex count, and player spawn transforms.

Build and run the unit tests:

```sh
bash scripts/test-bsp-reader.sh
```

Inspect a map locally without adding the map binary to Git:

```sh
bash scripts/test-bsp-reader.sh /path/to/gm_construct.bsp
```

The parser does not yet construct faces/triangles, brushes, collision hulls, visibility, displacement surfaces, lighting, materials, or a renderable world. Lump compression and all non-version-20 BSP variants are not supported yet. Unknown entities remain inert; `lua_run` is never executed.

This is a map-data foundation, not a running game engine.
