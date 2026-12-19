#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="/tmp/spawn-menu-controller-test"
c++ -std=c++14 -Wall -Wextra -Werror -I"$ROOT/src" \
  "$ROOT/src/game/sandbox_registry.cpp" "$ROOT/src/game/spawn_menu_model.cpp" \
  "$ROOT/src/game/addon_manifest.cpp" "$ROOT/src/game/addon_catalog_model.cpp" \
  "$ROOT/src/game/addon_catalog_controller.cpp" \
  "$ROOT/src/game/spawn_service.cpp" "$ROOT/src/game/spawn_menu_controller.cpp" \
  "$ROOT/tests/spawn_menu_controller_test.cpp" -o "$OUT"
"$OUT"
echo "Spawn menu controller tests passed."
