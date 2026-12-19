# PS4 Source Sandbox: initial gameplay architecture

## Product target

Build an original, offline-first sandbox game for PS4 using Source SDK technology where practical. It is inspired by Garry's Mod but is not represented as an official Garry's Mod port and does not depend on unavailable proprietary GMod binaries.

The first playable milestone is deliberately small: one map, a controllable player, a spawn menu, a handful of physics props, and reliable save-free sandbox interaction.

## First playable milestone

### Required
- Boot to a title/menu screen and enter one included test map.
- First-person movement, camera look, jump, and basic collision.
- Spawn a small curated set of props from a menu.
- Grab, move, rotate, freeze/unfreeze, and remove spawned props.
- Pause/exit cleanly and return to the menu.
- Display a simple performance/debug overlay during development.

### Explicitly deferred
- Multiplayer and networking.
- Large maps and complex scripted NPC behavior.
- Full original Garry's Mod compatibility.
- User-supplied binary addons and unrestricted native plugins.

### Spawn menu and Workshop-style content browser
The game should have a GMod-inspired spawn menu, opened with a controller-friendly menu button. It will use searchable/category tabs such as Props, NPCs, Weapons, Tools, and Addons. Selecting an entry spawns it into the world; context actions can include favorite, inspect, and remove. The menu is driven by the same registry used by gameplay, so addons can register new entries without hard-coding menu pages.

The game should also have an in-game Workshop-style browser, but it will be our own PS4-compatible addon service rather than assuming Steam Workshop works on PS4. It should list curated community addons with title, author, version, screenshots, compatibility, size, and changelog; support download, install, update, disable, uninstall, and favorites; and verify package hashes before installation. Downloaded addons are stored under the game's user-data directory and loaded only through the restricted addon API. The browser must show clear warnings and reject executable/native payloads. Offline play remains available: installed addons and the built-in spawn menu work without an internet connection. The in-game browser UI shell and catalog controller are implemented; actual hosting, moderation, and trusted network catalog/package endpoints still need to be built separately.

## Spawn menu implementation status

The first data layer is now implemented in `src/game/sandbox_registry.*`. It stores stable spawnable IDs, display names, category, optional model path, description, spawn offset, and enabled state. Registration rejects duplicate or malformed IDs, invalid categories, non-finite spawn offsets, and unsafe relative asset paths (including traversal, absolute paths, and backslashes).

`src/game/spawn_menu_model.*` is the first controller/UI-independent menu model. It filters registry entries by Props, NPCs, Weapons, Tools, or Addons; supports case-insensitive search across names, IDs, and descriptions; and tracks favorites. Host unit tests and PS4-target cross-compilation are wired into CI. The menu model is connected to controller navigation and a PS4 UI; spawning is handled by the separate validated spawn service.

### Workshop category UI integration

The Spawn Menu's existing **Addons** category now reads from the session's addon catalog instead of treating entries as spawnable world entities. The PS4 panel displays up to three catalog entries with compatibility and installed/enabled state; an empty catalog is explicitly labeled as offline or empty. Up/down selects entries, Cross toggles enabled state for installed compatible addons, and Triangle toggles favorites. The spawn-menu controller routes those actions through the catalog controller, and host tests cover navigation, enable, favorite, and the fact that confirming an addon does not spawn a prop.

The catalog can be populated from locally installed addon manifests and restores persisted favorites/enabled state. It remains empty when no addons are installed and no remote catalog source is configured. Remote catalog hosting and network package transfer are not yet available.

### Workshop catalog controller groundwork

`src/game/addon_catalog_controller.*` adds controller-friendly selection and actions for catalog entries. Up/down navigation wraps across the current filtered results; favorite toggles the selected entry; enable/disable is permitted only for installed addons that target the supported game API. Button rising-edge handling prevents a held DualShock button from repeating an action every frame. Empty results reset selection safely. Host tests cover navigation, held-button behavior, favorites, incompatible entries, and rejected enable actions; CI cross-compiles the controller for PS4.

The controller is a tested gameplay-layer component but is not yet connected to the PS4 Workshop screen or DualShock mapping. No remote catalog or package download endpoint is implemented yet.

### Workshop catalog model groundwork

`src/game/addon_catalog_model.*` adds the data model for a future in-game Workshop-style browser. It accepts validated addon manifests, retains entries that target a different game API so they can be shown as incompatible, computes package size when omitted, and supports case-insensitive search across addon name, ID, author, and description. It tracks favorite, installed, and enabled state; enabling is rejected unless the addon is both installed and API-compatible. Host tests cover duplicate IDs, unsafe manifests, search, compatibility, and state transitions, and CI cross-compiles the model for PS4.

This is catalog state and filtering only. It does not fetch a remote catalog, display screenshots, download or update packages, persist favorites, or provide a visible Workshop screen. Installation still goes through the separate validated addon installer.

### Remote Workshop catalog refresh service
The Workshop detail panel also displays the selected package's estimated download size in KiB, rounded up from the validated catalog payload total. This is catalog metadata only; it does not mean the package has been downloaded. The UI text buffers use explicit null terminators and are covered by the PS4 graphics cross-compile.

The PS4 Workshop browser now shows up to three entries at a time and scrolls the visible window to keep the selected addon on screen, including selections deep in a long catalog. The selected entry also shows its author, version, and a short description. Controller tests cover the visible-window calculation for later entries in a five-item catalog. The graphics changes are included in the PS4 build workflow; hardware rendering and controller behavior still require a real-console test.


`src/game/addon_catalog_refresh_service.*` now defines the catalog-source boundary and refresh orchestration. A platform/network adapter supplies parsed catalog entries through `IAddonCatalogSource`; the service validates the complete response, rejects duplicate IDs, and only then merges metadata into the live catalog. Existing installed, enabled, and favorite state is preserved when a remote entry updates its title, description, changelog, version, or manifest. A failed fetch or invalid response leaves the live catalog unchanged. Host tests cover metadata updates, state preservation, duplicate rejection, and source failures; CI runs the host tests and PS4-target compilation.

This is not yet a live Workshop connection: there is no configured catalog URL, HTTPS transport, response parser, screenshot CDN, package hosting, or server. The adapter must enforce HTTPS certificate validation, response-size bounds, and timeouts. No endpoint is hard-coded or invented in the game.

### Offline local addon package import

`src/game/addon_local_package_importer.*` adds a local, offline installation path for
validated `SBOXADD1` archives. It parses the package with the same strict size and
structure limits as the Workshop download path, rejects an addon ID already present in
the catalog, sends the manifest and payloads through the normal SHA-256-verifying,
transactional installer, then adds the installed item to the catalog. It does not execute
native code. Host tests cover a successful import, duplicate-ID rejection, and malformed
archives; CI also cross-compiles the importer for PS4.

The PS4 adapter `Ps4LocalAddonArchiveTransport` reads a package from
`/data/ps4_sandbox_packages/<addon-id>-<version>.sbox`. It creates the package folder
if missing, rejects unsafe IDs/versions and symlinked/non-regular files, and checks the
file size against the parser's maximum before allocating its buffer. The PS4 bootstrap
exposes `install_local_addon(id, version)`, which reads that file and passes its bytes to
the active session importer. The package can therefore be copied into that directory over
FTP; the expected filename for addon ID `local.props`, version `1.0.0` is
`local.props-1.0.0.sbox`.
To build a package on a PC, use the repository's standard-library-only packer:

```sh
python3 tools/package-addon.py --id local.props --name "Local Props" \
  --author "Creator" --version 1.0.0 --api-version 1 \
  --input-dir ./MyAddon --output ./local.props-1.0.0.sbox
```

The packer calculates SHA-256 hashes and writes the exact uncompressed archive format
expected by the PS4 parser. At startup, the PS4 bootstrap safely scans this folder, validates each archive, and adds
matching package metadata to the Addons browser. In the Addons category, select the local
package and press Square to invoke the import path. Cross still toggles enabled state and
Triangle toggles favorites. A successful import changes the entry to INSTALLED; a failed
import is rejected without marking the entry installed. The selected package filename and
its internal manifest ID/version must match.


This is the import service, not yet a complete FTP-to-menu workflow. A PS4 file source,
package-folder scanner, controller action, and visible import progress/error UI still need
to be connected. No package server or internet connection is required by the importer
itself; callers provide the archive bytes.

### Addon package validation groundwork

`src/game/addon_manifest.*` now defines a versioned metadata structure and validates addon IDs, numeric semantic versions, game API compatibility, unique safe payload paths, lowercase SHA-256 fields, file-count limits, and package/file size limits. Payload extensions are allow-listed for scripts and content assets; native/executable formats are rejected. The metadata validator is now used by the uncompressed `SBOXADD1` archive parser and the transactional installer. The parser enforces archive, manifest, file-count, and payload-size bounds; the installer verifies each payload's SHA-256 and writes both payload files and a generated `addon.manifest` through the storage transaction. Digital signatures and a trusted remote Workshop service are still not implemented.

### World-spawn and addon installation interfaces

`src/game/spawn_service.*` now turns a selected registry ID into a world-adapter spawn request. It validates enabled definitions, spawnable categories, model paths, finite camera transforms, and a bounded spawn distance; it tracks the handles it created and only removes those owned handles. A fake-world test covers the request and removal behavior. The actual PS4 world/physics implementation is not connected yet, so this is the tested gameplay service boundary rather than proof of in-game spawning.

`src/game/addon_installer.*` now checks that downloaded payloads exactly match the manifest file list and sizes, asks a platform-provided SHA-256 verifier to validate every file, and stages installation through a storage transaction interface. Any staging or commit failure triggers rollback. Host tests cover verification failures, manifest persistence, and rollback. The PS4 filesystem transaction adapter and SHA-256 verifier are implemented and cross-compiled. The archive parser and local package importer are implemented; digital signatures, trusted remote network downloads, and Workshop hosting remain future work.

### Physics-gun interaction groundwork

`src/game/physics_gun.*` adds a controller-independent interaction service for an entity handle selected by a future view trace. It supports grab, hold-position updates, bounded distance adjustment, rotation, release with throw velocity, freeze, and remove. Tests cover valid/invalid targets, hold transforms, rotation, throw, freeze, and removal. It is not yet bound to PS4 controller buttons; the world currently uses simple kinematic movement rather than full rigid-body simulation.
The world also exposes a nearest-hit ray query against its current axis-aligned entity bounds. The physics-gun service can acquire the nearest spawned entity directly from an eye position and forward vector, rather than requiring the caller to supply an arbitrary handle. This is a simple selection proxy, not model-triangle picking or a full Source trace mask.



### Controller-operated spawn menu logic

`src/game/spawn_menu_controller.*` now turns semantic controller button states into menu actions: open/close, category cycling, wraparound item selection, favorites, and spawning the selected registry item through the existing spawn service. Button edge detection prevents a held button from repeatedly confirming or toggling favorites. Host tests verify navigation, state transitions, and successful dispatch to the world adapter; CI cross-compiles the controller layer for PS4.

This is the menu interaction/controller layer only. It is not yet connected to the PS4 pad API, on-screen drawing, text entry/search UI, persistent favorites, or a complete game loop.


### Controller-driven physics-gun actions

`src/game/physics_gun_controller.*` maps semantic controller actions onto the physics-gun service: hold to acquire and move the aimed-at prop, release to let go, adjust hold distance, rotate, freeze, and remove. Edge-triggered actions are debounced so a held button does not repeatedly rotate, freeze, or delete. The host test covers these actions and the PS4 build workflow compiles the controller layer.

The input is currently a platform-neutral action state. The actual PS4 pad polling/button mapping, camera integration, and rendered crosshair/menu are still not wired into a running game.


### Integrated sandbox frame loop

`src/game/sandbox_game_loop.*` now provides a fixed 60 Hz simulation loop that coordinates player movement, spawn-menu actions, physics-gun actions, and world updates. Opening the spawn menu suppresses player movement and physics-gun actions; selected items are dispatched through the spawn service, and spawned entities advance through the world simulation. Host tests cover the combined sequence and invalid frame times. CI cross-compiles this orchestration layer for PS4.

The loop receives camera pose and semantic button states from its caller. It does not itself poll the DualShock, calculate a rendered camera, draw the HUD, load a map, or provide a complete game executable.


### Camera orientation from controller look input

`src/game/sandbox_camera_controller.*` consumes the existing mapped right-stick yaw/pitch deltas, updates player yaw, clamps vertical look, and computes a camera eye position and normalized forward direction from player position and orientation. This gives the menu and physics-gun systems a consistent camera pose. Host tests cover yaw wrapping, pitch limits, and invalid input; CI cross-compiles it for PS4.

The camera controller is ready to be called by a platform input/game frame adapter, but the PS4 pad polling and final rendered camera/HUD are still not wired to a running executable.


### Raw controller action adapter

`src/game/sandbox_input_adapter.*` now combines left/right stick mapping with the camera controller and translates semantic pad actions into the spawn-menu and physics-gun frame inputs. It produces the movement input and camera pose consumed by the integrated game loop. Host tests cover movement, look, jump, menu actions, and physics-gun actions; CI cross-compiles the adapter for PS4.

The raw button fields are intentionally semantic rather than hard-coded ScePad bit masks. A PS4-specific pad polling layer still needs to translate actual DualShock button states into these fields and call the adapter from the game loop.


### OpenOrbis DualShock 4 polling

`src/game/ps4_pad_input.*` now uses the actual OpenOrbis `scePadInit`, `scePadOpen`, `scePadRead`, and `scePadClose` API and the documented `OrbisPadData`/button masks. It converts stick axes and trigger pressure into the platform-neutral sandbox input structure, mapping Options to menu toggle, D-pad to navigation/rotation, Cross/Circle/Triangle/Square to actions, and R2 to physics-gun grab. The PS4 workflow compiles this adapter against the OpenOrbis headers.

The caller still has to supply the active PS4 user ID, poll once per frame, pass the result through `SandboxInputAdapter`, and call the game loop. This is a compiled platform adapter, not yet a complete bootable game integration or PKG.


### End-to-end sandbox runtime coordinator

`src/game/sandbox_runtime.*` connects a raw pad source, the input/camera adapter, and the fixed-step sandbox game loop. Each frame it polls the pad, maps sticks and buttons into movement/menu/physics-gun actions, calculates the camera pose, and advances the world/game systems. The pad source is abstracted behind `IRawSandboxPad`, so host tests can exercise the full sequence with a fake controller; the PS4 build compiles the coordinator separately from the OpenOrbis pad implementation.

This is now an end-to-end gameplay input pipeline at the code level. It still requires a real executable entry point to initialize the PS4 user/pad, construct the BSP/world/collision/registry/menu systems, load assets and maps, and render frames. No bootable game PKG is produced by this change.

## Runtime architecture

Keep game logic behind narrow interfaces so the initial sandbox layer can be tested independently from the eventual engine backend.

- `IPlatform`: controller input, timing, filesystem paths, logging, audio output, and application lifecycle.
- `IRenderer`: frame begin/end, camera, world geometry, materials, model submission, and UI drawing.
- `IWorld`: map entities, collision queries, rigid bodies, constraints, and world stepping.
- `IAssetSystem`: model/material/map lookup, loading, caching, and error reporting.
- `IPlayerController`: movement, view angles, collision, and interaction trace.
- `ISandboxRegistry`: registered props, weapons, tools, NPC definitions, and spawn-menu categories.
- `IScriptRuntime`: sandboxed Lua execution and bindings, introduced only after core runtime services are stable.

Avoid binding gameplay code directly to OpenOrbis APIs. Platform-specific implementations should live behind the platform interfaces.

## Gameplay systems

### Props and physics
Represent each spawnable prop as a definition containing a stable ID, display name, model/material references, collision type, mass, and spawn offset. Runtime instances own a world-body handle and a transform.

The first interaction tool should support:
- Trace from the player's view.
- Attach a selected body to a target point in front of the camera.
- Adjust distance and rotation.
- Release with configurable throw impulse.
- Freeze by disabling motion while preserving the transform.
- Remove only sandbox-spawned entities.

Start with a small known-safe set of primitive or bundled models. Do not assume arbitrary Source model formats are already supported until the asset pipeline is implemented.

### Weapons and tools
Separate weapons/tools from player input. Each registered item declares its ID, display metadata, input actions, and behavior. Implement a tool/physics interaction item first; add simple projectile weapons after collision, damage, and effects are stable.

### NPCs
NPC definitions should specify model, health, faction, movement profile, and a small state machine. The first NPC milestone can use simple idle/wander/chase behavior with deterministic navigation on a small test map. Avoid claiming full Source AI compatibility.

### Maps
Begin with one bundled test environment and a minimal map manifest. Map loading must validate required assets, establish collision/world geometry, and place the player at a spawn point. The current BSP reader extracts model meshes, player spawn entities, convex brush collision, swept hull traces, and model triangle raycasts; visual BSP rendering, node/leaf traversal, displacement support, and full map integration remain unfinished.

### Addons
Start with a data-driven manifest and Lua scripts loaded from a controlled addon directory. Expose a documented, versioned API for registering props, tools, weapons, NPC definitions, and menu categories. Scripts must run with restricted filesystem and native access. The long-term Workshop-style browser installs signed/hashed data-and-script addon packages into this controlled directory; binary plugins and unrestricted native code remain unsupported.

## Implemented movement groundwork

`src/game/player_controller.*` provides a fixed-step, Source-style movement foundation with normalized directional input, yaw-relative forward/right movement, ground friction, acceleration, air control, gravity, jumping, swept-hull collision through `BspPlayerCollision`, and a short ground probe. `PlayerState::yaw_radians` carries the view yaw supplied by the future camera/input layer. It is deliberately isolated behind `IPlayerCollision` so host tests can use a fake world and platform-specific collision can be replaced without rewriting movement. It is not yet connected to PS4 controller input, a camera/look system, a game loop, or a rendered player.

## Build and test gates

1. **SDK libraries:** header probe, mathlib, portable Tier1.
2. **Platform foundation:** controller input, clock, filesystem, logging, memory and threading abstractions compile for PS4.
3. **Runtime proof:** a real engine/runtime initializes the renderer, creates a world, and runs a frame on PS4. A diagnostic renderer demo alone does not satisfy this gate.
4. **World proof:** load one bundled map, move a player, and perform collision queries.
5. **Sandbox proof:** spawn and manipulate physics props on hardware.
6. **Content proof:** add a basic tool, one projectile weapon, and one simple NPC.
7. **Addon proof:** load a small Lua addon through the documented registry API.
8. **Release:** package, install, and test on the target PS4.

## Current status and hard dependency

The current CI compiles Source SDK header/mathlib/Tier1 components only. The audited public source inputs do not include the complete Source engine runtime. A legally usable compatible runtime or a separately implemented engine is still required before the game can become playable. The architecture above is a target design, not a claim that these systems already exist.


### BSP map loading and world-mesh extraction

`src/engine/bsp/bsp_map_loader.*` now provides a bounded map-loading path on top of the BSP parser. It accepts only relative paths under `maps/` ending in `.bsp`, rejects traversal and unsafe characters, caps map files at 256 MiB, parses into a candidate document, requires a world model, and extracts the world's indexed triangle mesh before publishing the loaded asset. A failed load leaves the caller's previous map asset untouched.

`src/platform/ps4/ps4_bsp_file_source.*` supplies the PS4-side POSIX file reader. It reads regular files from a configured content root (default `/app0`), checks the file size before allocation, handles interrupted reads, and rejects paths outside the map namespace. The intended packaged map location is `/app0/maps/<map>.bsp`.

Host tests build a small valid BSP fixture and verify path traversal rejection, bounded reads, spawn-entity parsing, world-model extraction, and malformed/missing map handling. CI cross-compiles the PS4 file source and loader. This is now a real map-file loading and geometry extraction path, but the extracted mesh is not yet submitted to a graphics backend; BSP visibility, materials, lightmaps, displacement surfaces, and the running PS4 application/PKG remain unfinished.


### Map-to-session application bootstrap

`src/game/sandbox_application.*` now owns the startup sequence above the map loader and gameplay session. It loads a named BSP asset, creates the session only after parsing and world-mesh extraction succeed, and keeps the map document alive for the collision adapters that reference it. It exposes the extracted world mesh to the future renderer, forwards frame ticks to the session, rejects a second start while already running, and destroys the session before releasing map data on stop.

The host integration test exercises map load, world geometry availability, player placement from the map's `info_player_start` entity, default spawn registry setup, a frame tick, duplicate-start rejection, and clean stop. CI also cross-compiles the application bootstrap for PS4. This is a map-to-gameplay startup coordinator, not yet the PS4 executable entry point: user initialization, pad open/close lifecycle, rendering, audio, title/menu UI, and PKG packaging still need platform integration.


### PS4 startup ownership and controller lifecycle

`src/platform/ps4/ps4_sandbox_bootstrap.*` now joins the PS4 pieces into one platform-owned startup object. The caller provides the active PS4 user ID and map path; the bootstrap opens the DualShock adapter, loads the BSP from the configured content root (default `/app0`), constructs the gameplay application/session, forwards frame ticks, and shuts down in safe ownership order. Failed map/session startup closes the pad and does not publish a running application. The object is cross-compiled in CI.

The remaining executable work is now narrower but still essential: obtain the active user ID from PS4 user-service APIs, create the application entry point and frame/timing loop, initialize graphics/audio, render the loaded world mesh and UI, and package the app plus map/assets into a PKG. The bootstrap is not itself a bootable ELF or PKG.


### PS4 graphics context foundation

`src/platform/ps4/ps4_piglet_context.*` is the initial graphics backend foundation using the OpenOrbis Piglet EGL/OpenGL ES 2.0 runtime. It loads the Piglet and precompiled-shader modules, configures the PS4 graphics memory, creates an EGL window surface and ES 2.0 context with a depth/stencil buffer, enables depth testing, presents frames, and tears down partially initialized state safely. Its compile step is wired into CI.

This is context and presentation setup only: it does not draw the BSP mesh yet. The next renderer step must load compatible PSSL shader binaries (the retail Piglet sample uses the precompiled shader library), upload the extracted world mesh, set the view/projection matrices, and submit depth-tested geometry. It must not assume runtime GLSL compilation is available on retail PS4.


### PS4 precompiled PSSL shader lookup

`src/platform/ps4/ps4_precompiled_shaders.*` adds an exact-name lookup over the `scePrecompiledShaderEntries` table exported by `libScePrecompiledShaders`. It returns a non-owning byte view and size for a matched binary, and rejects empty names, missing entries, and empty shader payloads. The module must be linked into the final executable with `-lScePrecompiledShaders`; the Piglet module and shader module must be loaded before lookup. CI cross-compiles the lookup object and archives it separately.

This does not claim a usable world shader has been selected or that BSP geometry is rendered. The next integration must identify compatible vertex/fragment shader entry names and their vertex attribute/uniform contract from the installed precompiled table, then link the shader library and upload the map mesh.


### Precompiled Piglet program creation

The PS4 shader layer now has a program builder that looks up named PSSL blobs, calls Piglet `glShaderBinary`, attaches and links the pair, validates link status, and resolves the known texmap attribute/uniform contract. It owns cleanup on failed creation and exposes an explicit destroy operation. The final executable must link the precompiled-shader library and call this while the Piglet EGL context is current.

Important shader limitation: OpenOrbis' sample names `texmap/v_2.vert` and `texmap/f_2.frag` and reports a single `a_vertex` vec4 attribute with model-view, projection, texture-space, sampler and opacity uniforms. The sample uses these for a textured screen-space quad with an orthographic projection. That pair is useful to prove PSSL program creation, but is not yet a suitable BSP world shader. The project must produce or identify a separate 3D vertex/fragment pair with a documented position/UV contract before claiming world rendering. A community custom-shader compiler PoC exists, but depends on Mesa3D and CLRX and is experimental; it is not yet integrated into this build.


### Perspective camera and BSP draw submission

`src/platform/ps4/ps4_world_renderer.*` adds a camera-matrix builder and a generic indexed-world draw path. It validates camera vectors and clipping/FOV parameters, constructs column-major right-handed view and perspective projection matrices, binds a caller-supplied PSSL program, sets its view/projection uniforms (and optional solid-color uniform), and submits the uploaded BSP mesh. The renderer intentionally accepts an explicit shader contract instead of silently using OpenOrbis' known 2D sample shader as a world shader.

This is the first connected camera-to-BSP draw submission code, but it is not yet a finished map renderer. A matching 3D PSSL shader with the expected position attribute and matrix uniforms must be available; the current BSP mesh still has no per-face UVs/materials/lightmaps, and the 16-bit mesh path rejects maps with more than 65,535 compact vertices. The new renderer is cross-compiled and archived by CI. No on-console visual result has been verified yet.


### First composed PS4 BSP graphics frame

`Ps4SandboxGraphics` composes the Piglet EGL context, extracted BSP world-mesh upload, custom precompiled world-shader lookup/program creation, perspective camera conversion, indexed draw submission, clear, and swap/present into one lifecycle. It accepts the loaded `bsp::MapAsset` and gameplay camera, and requires explicit shader entry names already present in `scePrecompiledShaderEntries`. This is a graphics composition layer, not yet the executable entry point; it does not create the PS4 user/pad bootstrap or package assets.

A first solid-color GLSL ES 1.00 shader pair now exists under `assets/shaders/ps4/`. The vertex shader uses `a_position`, `u_view`, and `u_projection`; the fragment shader uses `u_color`. An optional script invokes the experimental Mesa3D/CLRX Piglet shader PoC to produce binary files. That compiler is not part of CI and generated binaries are not automatically registered into OpenOrbis' precompiled shader table. Until that registration and real hardware validation are done, the source pair is a shader contract—not a confirmed working PS4 shader.


### Top-level PS4 game lifecycle

`Ps4SandboxGame` now joins the initial-user/pad bootstrap, BSP map loading, composed Piglet graphics, gameplay frame tick, and frame presentation. The executable can construct it, call `start("maps/gm_construct.bsp", vertex_shader_entry, fragment_shader_entry)`, then drive `frame(delta_seconds)` until it returns false; `stop()` releases graphics before gameplay/map resources. This is an integration class and build archive, not a `main()` entry point or PKG. It still requires shader binaries registered in the precompiled shader table, packaged map/assets, final link libraries, and on-console validation.


The custom shader compilation helper now also emits `ps4_custom_shader_table.cpp`, defining the same `scePrecompiledShaderEntries` ABI used by the OpenOrbis Piglet sample, with names `world_solid/v_1.vert` and `world_solid/f_1.frag` and MD5 metadata for each blob. This generated translation unit must be included in the final executable's link so the custom names are discoverable. The OpenOrbis sample's precompiled shader library also defines this symbol; the final link must deliberately select the custom table rather than accidentally using only the stock table. This registration/link behavior has not yet been proven on hardware.


### PS4 executable entry point and link stage

`src/platform/ps4/main.cpp` now provides a minimal process entry point: it constructs `Ps4SandboxGame`, requests `maps/gm_construct.bsp` and the custom `world_solid/v_1.vert` / `world_solid/f_1.frag` shader entries, then drives the game at a bounded 60 Hz frame delta while yielding with `sceKernelUsleep`. The executable build script compiles that entry point, collects the previously cross-compiled archives and BSP reader object, links with the OpenOrbis linker script and platform libraries, then invokes `create-fself` to emit an `EBOOT.BIN`.

This is currently a link/package pipeline experiment, not a usable release: it still needs a valid custom shader table and compatible shader binaries, the `gm_construct.bsp` content file in the app package, metadata/icon assets, and a full on-console startup/rendering test. CI link success would prove symbol resolution and executable generation only; it would not prove that the game starts or renders correctly.


### PS4 PKG packaging script

`scripts/package-ps4-sandbox.sh` now creates the app directory layout, copies the BSP map and icon, generates `sce_sys/param.sfo`, rebuilds the executable with a supplied custom shader table, and invokes OpenOrbis `create-gp4` / `PkgTool.Core pkg_build`. It deliberately refuses to package without all three external assets: `PS4_MAP_BSP`, `PS4_ICON_PNG`, and `PS4_SHADER_TABLE_CPP`. The shader table must come from the experimental compiler pipeline and the icon must be a real 512x512 PNG. The user's uploaded BSP has not been inserted into the repository or CI runner, so no PKG is generated yet.


The first full executable link exposed a relocation failure because the BSP reader and static game archives had been compiled without position-independent code. The PS4 cross-compile scripts now build their objects with `-fPIC`, including the BSP reader, game systems, platform adapters, renderer, and entry point. The link is being rerun against these corrected archives; no executable or package is considered validated until that CI link passes.


### Live prop proxy rendering

- The PS4 frame path now passes the active `SandboxWorld` into the graphics layer after each gameplay tick.
- Up to 256 spawned entities are converted into a combined, axis-aligned box-proxy mesh and drawn after the BSP world using the world shader's optional color uniform.
- These proxies are the visible representation of the same entity positions and bounds used by the physics gun and collision simulation. Moving or throwing a prop therefore updates its rendered position.
- The prop GPU mesh uses `GL_DYNAMIC_DRAW` and reuses its existing vertex/index buffers between frames rather than allocating new GL buffers every frame.
- This is deliberately a temporary primitive renderer: it does not yet load Source MDL/VTX/VVD models, materials, textures, lighting, or rotated prop geometry. It makes the sandbox interaction visible while the Source model pipeline is still missing.
- The controller spawn menu now has a basic camera-facing rendered panel; see the visible spawn menu section below.


### Built-in prop proxy bounds

- The three initial spawn-menu props now receive distinct conservative bounds: crate (16,16,16), oil drum (12,12,18), and chair (12,12,22) in Source-style world units.
- Those bounds are shared by the kinematic collision sweep, physics-gun ray selection, and temporary box rendering, so the visible proxy and interaction volume agree.
- They are not extracted from the Source model files; actual model collision hulls and rotated bounds remain future work.


### Visible controller spawn menu

- The PS4 graphics frame receives the live `SandboxSession`, so it renders the same spawn-menu model and selected index used by gameplay.
- When open, it draws a camera-facing panel with a bitmap-font title, current category, up to five registered item names, and a highlighted selected row.
- The initial menu lists the built-in crate, oil drum, and chair. Category changes and selection continue to come from the existing controller input adapter and spawn-menu controller; the renderer does not maintain separate menu state.
- The panel uses the existing 3D world shader and dynamic GPU meshes. It is an early readable UI, not yet the full GMod spawn browser: no thumbnails, search keyboard, scrolling beyond the first five entries, favorites page, tooltips, or Workshop browser.
- Visual readability, depth overlap, camera orientation, and controller behavior still require testing on the actual PS4. CI can cross-compile the renderer but cannot prove the menu looks correct on screen.


### Source studio-model metadata loader groundwork

- `src/engine/studio/studio_model_loader.*` now recognizes Source Studio MDL v48 files (the common Source SDK 2013 model format) and validates the `IDST` signature, declared file length, model name, hull bounds, bone/texture limits, and body-part table ranges.
- It extracts model hull bounds and body-part names/counts, and derives the matching `.vvd` vertex-data and `.dx90.vtx` optimized-mesh paths. Paths are restricted to safe relative `models/*.mdl` names and file reads are capped at 64 MiB.
- Host tests cover valid metadata, unsafe paths, missing/truncated files, unsupported versions, and invalid declared lengths. CI also cross-compiles this loader for PS4.
- The sandbox application now passes its content file source into the session. At startup, each built-in prop's MDL metadata is loaded when present; validated hull bounds are registered with the world and override the conservative hard-coded bounds for subsequently spawned instances. Missing model files safely retain the fallback bounds.
- `StudioModelLoader::load_vertex_data` parses the matching Source VVD v4 header, verifies its checksum against the MDL, validates LOD0/fixup ranges, and extracts LOD0 positions, normals, and UVs into a bounded vertex array. Host tests include a synthetic VVD fixture and a checksum-mismatch case; this test and the PS4 cross-compile passed in CI run #387.
- `StudioModelLoader::load_optimized_mesh` validates the matching Source VTX v7 header/checksum and walks body-part/model/LOD0/mesh/strip-group tables using bounded relative offsets. The MDL parser also records each model's vertex count and byte-based `vertexindex` (converted to a VVD vertex base), plus each mesh's vertex count and local vertex offset. VTX `origMeshVertID` values are mapped through both the model's shared-VVD base and the mesh-local base before indexing the VVD array. Triangle lists and strips become triangle indices, while unsupported primitive flags, unaligned model vertex offsets, and malformed ranges are rejected. Synthetic fixtures exercise a non-zero model base and non-zero mesh offset together; real game assets are still needed for production validation.
- `SandboxSession` now attempts to load MDL, VVD, and DX90 VTX geometry for each registered built-in prop when the platform file source provides all required files. Successfully decoded assets are cached by model path and exposed read-only to the renderer. Missing or unsupported content continues to use the fallback prop bounds and box proxy.
- The PS4 graphics frame now builds a bounded combined mesh for spawned entities with cached model assets, applies each entity's current Euler rotation and world translation on the CPU, and uploads it through a reusable dynamic GPU mesh. Entities without a loaded model still use the box proxy. This first rendering path omits Source materials, textures, lighting, bone skinning, flexes, and animation; it also rebuilds transformed vertices each frame and is a prototype rather than optimized production rendering.
- VVD/VTX extraction is still limited to LOD0 triangle lists/strips and the cached geometry path has not yet been validated with real game content on a PS4. The loader now explicitly rejects VTX strip groups with flex/skinning flags or strips that require bone transforms, so unsupported deformation is not silently rendered as incorrect static geometry. Skeletal skinning, tangents, flexes, VMT/VTF materials, and animated models remain unsupported. Real prop model files must also be present in the app content directory; the BSP map alone does not provide those external models.

### Restricted addon registration API groundwork

`src/game/addon_registration_api.*` introduces the narrow C++ registration boundary intended for a future embedded Lua runtime. It currently exposes only `register_prop`: addon-local IDs are namespaced under the addon ID, model paths are confined beneath `addons/<addon-id>/`, text and path inputs are validated, duplicate global IDs are rejected, and each addon is limited to 64 registered props. Registrations are staged first; the loader can discard them if a script fails, or commit them after successful loading. Commit preflights global IDs so a collision does not leave earlier entries from that addon registered. It has no filesystem, network, process, native-code, or unrestricted engine access.

This is **not a Lua interpreter or Lua script loader**. The existing package format can carry allow-listed Lua source files, but those files are not executed and this API is not yet called by scripts. The API has host tests and a PS4 cross-compile step in CI. The next step is to embed a compatible Lua runtime and expose only these validated registration calls through a restricted binding layer; tools, weapons, and NPC registration are not exposed yet.

### Addon script loading service boundary

`src/game/addon_script_load_service.*` now connects enabled, installed, API-compatible catalog entries to an abstract script source and runtime. It selects only safe `lua/*.lua` manifest paths, sorts scripts for deterministic load order, caps each script at 256 KiB, caps each addon at 2 MiB and 64 scripts, and stages registrations through `AddonRegistrationApi`. If a read or execution fails, that addon's pending registrations are discarded; after all its scripts succeed, the registrations are committed together. Host tests cover enabled/disabled filtering and rollback after a script failure, and CI cross-compiles the service for PS4.

`Ps4AddonScriptSource` now implements the source side for installed packages. It opens the addon root and every path component using descriptor-relative `openat` calls with directory/no-follow flags, accepts only `lua/*.lua`, rejects symlinks and traversal, requires a regular file, and caps reads at 256 KiB. Host filesystem tests cover normal reads, traversal, symlinks, wrong extensions, and oversize files; CI also cross-compiles this PS4 adapter. The adapter is not yet wired into the running game or a Lua VM.

The script source and runtime are interfaces only. There is still no embedded Lua interpreter, no PS4 Lua VM implementation, and no live script execution in the game. A future runtime must enforce instruction/time and memory budgets and expose only the narrow registration API—never unrestricted filesystem, network, process, native module, or engine bindings. The loader archive is a separately compiled component and is not yet connected to the PS4 game lifecycle.

### Workshop package and installed-addon services

- `AddonDownloadService` coordinates a catalog selection with an `IAddonPackageSource`, checks the fetched manifest against the exact catalog ID/version/API/file list, then delegates payload size/hash verification and transactional installation to `AddonInstaller`. Catalog installed-state changes only after a successful install.
- `AddonDiscoveryService` refreshes installed-state from an `IInstalledAddonSource`. It validates every manifest and rejects duplicate IDs before changing catalog state; locally installed addons absent from the remote catalog are added as local entries.
- The platform-neutral services have host tests and PS4 cross-compile probes. A concrete POSIX-based PS4 scanner now lives in `src/platform/ps4/ps4_installed_addon_source.*`; it scans a configured user-data root, ignores symlinked/non-directory entries, caps directory count and manifest size, and rejects malformed manifests or folder/ID mismatches. The scanner is compiled by `scripts/build-ps4-installed-addon-source.sh`.
- Each addon resides in its own directory named exactly after its addon ID and contains `addon.manifest`. The manifest is UTF-8 line-oriented text, not JSON: required scalar keys are `id`, `name`, `author`, `version`, `format_version`, and `game_api_version`; each file is declared as `file=relative/path|64-character-sha256|size-in-bytes`. Blank lines and lines beginning with `#` are ignored. Duplicate/unknown scalar keys and malformed file rows are rejected. Example:
  ```
  id=community.example
  name=Example Addon
  author=Community
  version=1.0.0
  format_version=1
  game_api_version=1
  file=lua/autorun/example.lua|0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef|128
  ```
- `Ps4SandboxBootstrap` now owns the scanner at `/data/ps4_sandbox_addons` and passes it through `SandboxApplication` into `SandboxSession`. Session startup refreshes the Workshop catalog from local manifests, so locally installed addons can appear in the Addons category without a network connection. Failure to read addon storage does not prevent the offline game from starting. The folder is created on first scan if absent.
- Installed addon discovery now verifies every declared payload exists as a regular file with the exact declared size. It rejects symlinks and unsafe path components while walking each relative path. Hash verification remains part of the installer transaction, not the startup scanner.
- Addon enabled/favorite settings are persisted by `Ps4AddonStateStore` in `/data/ps4_sandbox_addons_state.txt`. The bounded line format is `addon.id|enabled(0-or-1)|favorite(0-or-1)`. Writes use a temporary file, `fsync`, and atomic rename. Session startup restores settings only after installed-addon discovery; menu changes save the catalog state. Malformed or oversized state files are rejected without partially applying entries.
- The scanner validates manifests and the presence/type/size of every declared payload. Addon favorites/enabled state are persisted separately. Addon scripts are not yet loaded or executed; a trusted HTTPS package source and hosted catalog remain unimplemented.


### Workshop package installation session integration

`SandboxSession::install_addon(id)` now connects the catalog to the existing validated download/install pipeline. The session accepts injected package-source, SHA-256 verifier, and transactional-storage interfaces; it refuses installation if any dependency is absent. The download service checks that the received manifest exactly matches the selected catalog version, and the installer validates payload paths, sizes, hashes, and rollback behavior before the catalog is marked installed. Successful installs also persist the addon enabled/favorite state.

Host session tests use a fake package source, verifier, and storage transaction to exercise the full session call path. The PS4 bootstrap supplies the production SHA-256 verifier and transactional filesystem storage, and the session archive includes the download and installer services. The remaining missing piece is a real trusted HTTPS package source and remote catalog endpoint, so the console cannot download community packages yet.


### PS4 addon integrity and filesystem installation

The PS4 bootstrap now owns a portable SHA-256 verifier and a filesystem transaction
adapter rooted at `/data/ps4_sandbox_addons`, and injects both into the application
session's addon installation path. Payload hashes are checked before storage begins.
The storage adapter writes into a per-addon staging directory using descriptor-relative
`openat`/`mkdirat` operations with no-follow flags, rejects traversal and symlinked path
components, syncs written files, and atomically renames the completed directory into place.
It also recovers interrupted staging/backup renames on the next install attempt, restoring
the previous addon if a crash happened before the replacement was committed. Existing addon directories are moved aside during replacement
and restored if the new directory cannot be committed. The host tests cover first
install, replacement, invalid paths, and rollback.

The strict `AddonPackageArchive` parser now defines the package container used by a future
transport adapter. The format is uncompressed and begins with the eight-byte magic
`SBOXADD1`, followed by a little-endian 32-bit manifest length, the UTF-8 line-oriented
manifest described above, a little-endian 32-bit payload count, and then each payload as
a little-endian 16-bit path length, path bytes, little-endian 32-bit data length, and
raw data bytes. It enforces the existing 64 KiB manifest, 256-file, 32 MiB per-file,
and 128 MiB total payload limits; rejects duplicate paths, mismatched sizes, unsupported
manifest entries, truncation, and trailing bytes. The parser deliberately performs no
decompression and accepts no executable/native file extensions. Payload hashes are
still checked by `AddonInstaller` before storage.

`AddonArchivePackageSource` now bridges a raw `IAddonArchiveTransport` response into
that parser and the existing `IAddonPackageSource` contract. It verifies the returned
archive identity matches the requested addon ID and version before exposing manifest or
payload data to `AddonDownloadService`. This keeps transport-specific HTTPS/network code
separate from package validation. A fake-transport host test covers valid data, malformed
archives, identity mismatch, and transport failure. The adapter itself is not a network
implementation: a future transport must enforce HTTPS certificate validation, bounded
streaming (reject responses over the package cap before buffering), and timeouts.

Host parser tests and a PS4-target compile step are now part of CI. This completes the
local package parsing, integrity, and storage layers, but not the network transport:
there is still no configured trusted HTTPS package source, remote catalog endpoint,
or community hosting service, so online Workshop downloads are not available yet.


### Local package browser and controller import

The PS4 local package transport now enumerates up to 128 regular .sbox files from
/data/ps4_sandbox_packages. It opens the directory without following a symlink,
ignores symlinked/non-regular package entries, validates the filename shape
<addon-id>-<version>.sbox, enforces the archive size cap, and sorts the results. At
startup, the bootstrap parses each archive and adds it to the Addons catalog only when the
internal manifest ID and version exactly match the filename. Invalid or mismatched
archives are omitted from the browser.

The DualShock Square button is now mapped to a debounced import_local action while the
Addons category is open. The bootstrap resolves the selected catalog item's ID/version,
loads the matching archive, checks the manifest identity again, and calls the session's
normal local importer. The normal installer still performs SHA-256 verification and the
transactional write. The controller test covers one-shot Square handling; transport tests
cover directory enumeration and symlink rejection. Detailed on-screen failure messages,
package updates, and Lua execution are still not implemented.


### Restricted Lua runtime foundation

The project now pins the official Lua 5.4.9 source archive by SHA-256 and prepares it from lua.org during CI/build preparation. The PS4 build script compiles the Lua core and only the base, table, string, math, and UTF-8 libraries, then compiles the C++ addon runtime adapter. The standalone interpreter, compiler, I/O, OS, package loader, coroutine, and debug libraries are not included in the sandbox archive.

`LuaAddonScriptRuntime` creates a separate temporary VM for each addon's registration pass (one VM at a time, discarded after each addon finishes), with an 8 MiB allocator ceiling per VM and a 2 Mi-instruction budget per script. It removes file/bytecode loading, garbage-collector control, metatable mutation, protected-call functions, output functions, and `string.dump`. Removing `pcall`/`xpcall` is deliberate: addon scripts must not catch and repeatedly suppress the instruction-budget hook error. Scripts within one addon share globals; different addons do not. The only game-facing API is `sandbox.register_prop(...)`, backed by the staged registration transaction. The callback uses a VM-owned context whose API pointer is cleared after every script call, preventing retained Lua closures from holding a dangling C++ API pointer.

The host tests exercise safe library exposure, prop registration across multiple scripts, addon isolation, instruction-budget termination, and memory exhaustion. The PS4 bootstrap now supplies the secure installed-script source and Lua runtime to the sandbox application. The session loads enabled, compatible installed addons after discovery and saved settings are restored, then refreshes the spawn menu so registered props appear there. The runtime archive is included in the final executable link inputs. The PS4 cross-compile and final ELF link passed in GitHub Actions run #718. That workflow artifact is `sandbox.elf`: it is not an `eboot.bin` or installable PKG. The current workflow does not supply the required precompiled PSSL shader table, map asset, or 512x512 icon to the packaging script. A PS4 hardware run remains required.


### Installed addon model assets

Addon prop registrations resolve model paths to `addons/<addon-id>/models/...`. The Source studio model loader now accepts that safe namespaced path form in addition to built-in `models/...` assets. `Ps4BspFileSource` routes `addons/` paths to `/data/ps4_sandbox_addons/<addon-id>/` and opens the addon root, directories, and final file without following symlinks; other content paths remain rooted under `/app0`. Reads still require regular files and enforce the caller's byte limit. Host tests cover built-in files, maps, installed addon model files, traversal, oversized reads, and symlinked files/directories. This closes the earlier gap where custom props could register but their model files were not addressable by the model loader.
