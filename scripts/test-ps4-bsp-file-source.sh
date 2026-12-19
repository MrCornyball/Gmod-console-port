#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${TMPDIR:-/tmp}/ps4-bsp-file-source-test"
"${CXX:-c++}" -std=c++14 -Wall -Wextra -Werror -pedantic -I"$ROOT/src" \
  "$ROOT/src/platform/ps4/ps4_bsp_file_source.cpp" \
  "$ROOT/tests/ps4_bsp_file_source_test.cpp" -o "$OUT"
"$OUT"
echo "PS4 BSP/addon asset file source tests passed."
