# Addon Lua API (initial)

This is the first, intentionally small scripting API. It is not Garry's Mod Lua compatibility.

## Registering a prop

Put a Lua file under `lua/` in the addon package and include it in the package manifest. For example, `lua/autorun/props.lua`:

```lua
sandbox.register_prop(
    "wood_crate",
    "Wooden Crate",
    "models/wood_crate.mdl",
    "A crate supplied by this addon"
)
```

The prop ID is namespaced automatically as `<addon-id>.wood_crate`. The model path must be a safe relative `models/*.mdl` path and is resolved beneath `addons/<addon-id>/`; absolute paths, traversal, other directories, and non-MDL files are rejected. Props are staged during script execution and committed only after all Lua scripts for that addon succeed. If any script fails, that addon's staged registrations are discarded. On PS4, the model loader accepts the `addons/<addon-id>/models/...` form and the platform file source reads it from `/data/ps4_sandbox_addons/<addon-id>/` using no-follow, descriptor-relative file access. Built-in `models/...` assets continue to come from the game content directory.

## Available environment

The initial runtime exposes a limited base environment plus the table, string, math, and UTF-8 libraries. It does not expose filesystem, OS, package loading, debug, coroutine, or native-module access. File/bytecode loading, `string.dump`, output functions, protected-call functions, garbage-collector control, and metatable mutation are removed.

Each addon has a separate VM. Scripts within the same addon share globals and run in sorted path order. Limits are currently 256 KiB per script, 2 MiB total script source per addon, 8 MiB Lua memory per addon VM, 2 Mi instructions per script, and one active addon VM at a time; the VM is released after that addon's registration pass.

## Current limitations

- Only prop registration is implemented. Tools, weapons, NPCs, hooks, entities, and arbitrary gameplay code are not exposed.
- No GMod Lua API compatibility is promised.
- The PS4 bootstrap now wires script loading into startup; enabled, compatible installed addons are loaded after saved settings are restored. New packages imported while the game is running are picked up on the next restart (no hot reload yet).
- PS4 cross-compilation, final linking, and hardware execution still need to pass before this is considered verified on-console.
- The initial API and quotas may change before the first playable build.
