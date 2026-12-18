#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="/tmp/spawn-menu-model-test"
c++ -std=c++14 -Wall -Wextra -Werror -I"$ROOT/src" \
  "$ROOT/src/game/sandbox_registry.cpp" "$ROOT/src/game/spawn_menu_model.cpp" \
  "$ROOT/tests/spawn_menu_model_test.cpp" -o "$OUT"
"$OUT"
echo "Spawn menu model tests passed."
