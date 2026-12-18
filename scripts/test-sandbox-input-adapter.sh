#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="/tmp/sandbox-input-adapter-test"
c++ -std=c++14 -Wall -Wextra -Werror -I"$ROOT/src" \
  "$ROOT/src/game/controller_input.cpp" "$ROOT/src/game/sandbox_camera_controller.cpp" \
  "$ROOT/src/game/sandbox_input_adapter.cpp" "$ROOT/tests/sandbox_input_adapter_test.cpp" -o "$OUT"
"$OUT"
echo "Sandbox input adapter tests passed."
