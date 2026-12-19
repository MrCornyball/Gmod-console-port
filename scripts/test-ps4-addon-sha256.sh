#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${TMPDIR:-/tmp}/ps4-addon-sha256-test"
"${CXX:-c++}" -std=c++14 -Wall -Wextra -Werror -pedantic -I"$ROOT/src" \
  "$ROOT/src/platform/ps4/ps4_addon_sha256.cpp" \
  "$ROOT/tests/ps4_addon_sha256_test.cpp" -o "$OUT"
"$OUT"
echo "PS4 addon SHA-256 verifier tests passed."
