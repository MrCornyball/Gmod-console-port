#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${TMPDIR:-/tmp}/ps4-addon-script-source-test"
"${CXX:-c++}" -std=c++14 -Wall -Wextra -Werror -pedantic -I"$ROOT/src" \
  "$ROOT/src/game/sandbox_registry.cpp" \
  "$ROOT/src/platform/ps4/ps4_addon_script_source.cpp" \
  "$ROOT/tests/ps4_addon_script_source_test.cpp" -o "$OUT"
"$OUT"
echo "PS4 addon script source tests passed."
