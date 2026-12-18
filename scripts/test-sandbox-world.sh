#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="/tmp/sandbox-world-test"
c++ -std=c++14 -Wall -Wextra -Werror -I"$ROOT/src" \
  "$ROOT/src/engine/bsp/bsp_reader.cpp" "$ROOT/src/game/sandbox_registry.cpp" "$ROOT/src/game/spawn_service.cpp" \
  "$ROOT/src/game/sandbox_world.cpp" "$ROOT/tests/sandbox_world_test.cpp" -o "$OUT"
"$OUT"
echo "Sandbox world tests passed."
