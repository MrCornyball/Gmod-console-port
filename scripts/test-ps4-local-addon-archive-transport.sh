#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${TMPDIR:-/tmp}/ps4-local-addon-archive-transport-test"
"${CXX:-c++}" -std=c++14 -Wall -Wextra -Werror -pedantic -I"$ROOT/src" \
  "$ROOT/src/platform/ps4/ps4_local_addon_archive_transport.cpp" \
  "$ROOT/tests/ps4_local_addon_archive_transport_test.cpp" -o "$OUT"
"$OUT"
echo "PS4 local addon archive transport tests passed."
