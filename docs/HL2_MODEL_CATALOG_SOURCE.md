# Half-Life 2 model path reference

## External reference

The community Gist [Codingale: a list of all HL2 models](https://gist.github.com/Codingale/5c81663a896bcd080efbc45c836de3b9) is a filename/path inventory for models in the Half-Life 2 `hl2_misc_dir.vpk` content set.

It is useful as a discovery index for a future built-in model browser. It is not a model asset pack and does not contain the binary model data.

## How the game should use it

Do not register every path as a spawnable prop. The list includes player viewmodels, weapon viewmodels, animation companions, gibs, effects, editor helpers, vehicles, NPCs, and ordinary props. A future import/catalog tool should classify candidates and let the content owner choose which assets to include.

Initial useful groups to curate:
- Props: furniture, crates, barrels, doors, machinery, and common objects under `models/props_*`, `models/furniture*`, and `models/items`.
- NPCs/characters: character and creature models such as citizens, Combine soldiers, headcrabs, zombies, and Vortigaunts.
- Weapons: world models under `models/weapons/w_*`; the `v_*` entries are first-person viewmodels and should not be offered as ordinary spawned props.
- Vehicles: vehicle models, subject to checking their dependencies and complexity.

## Runtime asset requirements

A path ending in `.mdl` alone is not sufficient. The current Source studio loader expects a compatible MDL plus its matching VVD and DX90 VTX files to build static LOD0 geometry. The current renderer still lacks full Source material/texture support, skeletal animation, flexes, and full vehicle behavior. A model may therefore load only as a geometry prototype or fall back to a proxy.

To use any listed asset, the user must provide the actual content from a legally obtained compatible Source game installation, including required companion files. The Gist does not grant rights to redistribute Valve game assets. Keep third-party game content out of this repository unless its redistribution rights are clear.

## Next implementation step

Build an importer that reads a user-provided model-path list, normalizes separators, rejects traversal/absolute paths, checks that each model and its required companion files exist, then emits a curated spawn catalog. Keep the catalog separate from the assets themselves and make missing dependencies visible in the Workshop/spawn browser.
