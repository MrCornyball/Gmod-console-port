#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="/tmp/sandbox-camera-controller-test"
c++ -std=c++14 -Wall -Wextra -Werror -I"$ROOT/src" \
  "$ROOT/src/engine/bsp/bsp_reader.cpp" "$ROOT/src/game/player_controller.cpp" \
  "$ROOT/src/game/controller_input.cpp" "$ROOT/src/game/sandbox_camera_controller.cpp" \
  "$ROOT/tests/sandbox_camera_controller_test.cpp" -o "$OUT"
"$OUT"
echo "Sandbox camera controller tests passed."
