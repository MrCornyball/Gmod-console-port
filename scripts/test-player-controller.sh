#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="/tmp/player-controller-test"
c++ -std=c++14 -Wall -Wextra -Werror -I"$ROOT/src" "$ROOT/src/game/player_controller.cpp" "$ROOT/src/game/controller_input.cpp" "$ROOT/src/engine/bsp/bsp_reader.cpp" "$ROOT/tests/player_controller_test.cpp" -o "$OUT"
"$OUT"