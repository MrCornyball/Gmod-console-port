#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${TMPDIR:-/tmp}/ps4-addon-state-store-test"
"${CXX:-c++}" -std=c++14 -Wall -Wextra -Werror -pedantic -I"$ROOT/src" \
  "$ROOT/src/platform/ps4/ps4_addon_state_store.cpp" \
  "$ROOT/tests/ps4_addon_state_store_test.cpp" -o "$OUT"
"$OUT"
echo "PS4 addon state persistence tests passed."
