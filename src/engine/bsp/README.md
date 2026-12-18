# Source BSP reader

The first BSP milestone is a defensive, read-only parser for Source BSP version 20.

Implemented:
- Validates the `VBSP` signature, version, complete 64-entry lump directory, signed offsets, lengths, and header overlap.
- Reads the entity lump without executing embedded scripts.
- Extracts `info_player_start` origins and optional angles.
- Reads the vertex lump (12-byte XYZ float records) and rejects non-finite coordinates.
- Validates edge and surfedge record ranges, reads 56-byte face records, and builds triangle-fan indices for polygon faces.
- Stores a triangle-index offset/count range for every BSP face, preserving raw face numbering so model face ranges can select their geometry.
- Reads collision planes, brush sides, and convex brush ranges, validating all plane and side references.
- Provides point-in-convex-brush and point-in-solid-brushes queries using brush contents masks.
- Sweeps an axis-aligned hull through convex brushes, reporting hit fraction, end position, plane normal, brush index, and start/all-solid states; useful groundwork for player movement collision.
- Parses world and submodel bounds, head-node IDs, and face ranges from 48-byte model records.
- Extracts a compact per-model triangle mesh, remapping source vertex indices and retaining model bounds.
- Raycasts against model triangles and reports the nearest hit position, normal, distance, and source face index for player/tool/weapon targeting.
- Provides a small host-side inspector for file metadata, parsed vertex count, extracted world-mesh vertex/triangle counts, world bounds, and player spawn transforms.

Build and run the unit tests:

```sh
bash scripts/test-bsp-reader.sh
```

Inspect a map locally without adding the map binary to Git:

```sh
bash scripts/test-bsp-reader.sh /path/to/gm_construct.bsp
```

The parser reads brush definitions and plane references, supports point-in-brush queries, exposes validated world-model bounds and face ranges, and can extract compact model meshes. It does not yet provide swept collision, player movement, or a full collision hull system. It also does not parse visibility, displacement surfaces, lighting, materials, or produce a renderable world. Face triangulation is a basic polygon fan and still needs map-level visual validation, especially for displacement and concave surfaces. Lump compression and all non-version-20 BSP variants are not supported yet. Unknown entities remain inert; `lua_run` is never executed.

This is a map-data foundation, not a running game engine.
