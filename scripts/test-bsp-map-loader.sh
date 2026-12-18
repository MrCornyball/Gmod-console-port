#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${TMPDIR:-/tmp}/bsp-map-loader-test"
mkdir -p "$(dirname "$OUT")"
"${CXX:-c++}" -std=c++14 -Wall -Wextra -Werror -pedantic \
  "$ROOT/src/engine/bsp/bsp_reader.cpp" \
  "$ROOT/src/engine/bsp/bsp_map_loader.cpp" \
  "$ROOT/tests/bsp_map_loader_test.cpp" -o "$OUT"
"$OUT"
echo "BSP map loader tests passed."
