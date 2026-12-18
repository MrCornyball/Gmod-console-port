#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="/tmp/physics-gun-controller-test"
c++ -std=c++14 -Wall -Wextra -Werror -I"$ROOT/src" \
  "$ROOT/src/engine/bsp/bsp_reader.cpp" "$ROOT/src/game/sandbox_registry.cpp" "$ROOT/src/game/spawn_service.cpp" \
  "$ROOT/src/game/sandbox_world.cpp" "$ROOT/src/game/physics_gun.cpp" \
  "$ROOT/src/game/physics_gun_controller.cpp" "$ROOT/tests/physics_gun_controller_test.cpp" -o "$OUT"
"$OUT"
echo "Physics gun controller tests passed."
