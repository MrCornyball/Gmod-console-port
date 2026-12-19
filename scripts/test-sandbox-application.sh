#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${TMPDIR:-/tmp}/sandbox-application-test"
"${CXX:-c++}" -std=c++14 -Wall -Wextra -Werror -pedantic -I"$ROOT/src" \
  "$ROOT/src/engine/bsp/bsp_reader.cpp" "$ROOT/src/engine/bsp/bsp_map_loader.cpp" \
  "$ROOT/src/engine/studio/studio_model_loader.cpp" \
  "$ROOT/src/game/player_controller.cpp" "$ROOT/src/game/controller_input.cpp" \
  "$ROOT/src/game/sandbox_camera_controller.cpp" "$ROOT/src/game/sandbox_input_adapter.cpp" \
  "$ROOT/src/game/sandbox_registry.cpp" "$ROOT/src/game/addon_manifest.cpp" \
  "$ROOT/src/game/addon_catalog_model.cpp" "$ROOT/src/game/addon_catalog_controller.cpp" \
  "$ROOT/src/game/addon_catalog_refresh_service.cpp" \
  "$ROOT/src/game/addon_package_archive.cpp" \
  "$ROOT/src/game/addon_local_package_importer.cpp" \
  "$ROOT/src/game/addon_installer.cpp" "$ROOT/src/game/addon_download_service.cpp" \
  "$ROOT/src/game/spawn_service.cpp" \
  "$ROOT/src/game/spawn_menu_model.cpp" "$ROOT/src/game/spawn_menu_controller.cpp" \
  "$ROOT/src/game/sandbox_world.cpp" "$ROOT/src/game/physics_gun.cpp" \
  "$ROOT/src/game/physics_gun_controller.cpp" "$ROOT/src/game/sandbox_game_loop.cpp" \
  "$ROOT/src/game/sandbox_runtime.cpp" "$ROOT/src/game/sandbox_session.cpp" \
  "$ROOT/src/game/addon_registration_api.cpp" "$ROOT/src/game/addon_script_load_service.cpp" \
  "$ROOT/src/game/sandbox_application.cpp" "$ROOT/src/game/addon_discovery_service.cpp" \
  "$ROOT/tests/sandbox_application_test.cpp" -o "$OUT"
"$OUT"
echo "Sandbox application startup tests passed."
