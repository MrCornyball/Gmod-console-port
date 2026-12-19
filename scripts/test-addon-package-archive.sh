#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="/tmp/addon-package-archive-test"
c++ -std=c++14 -Wall -Wextra -Werror -I"$ROOT/src" \
  "$ROOT/src/game/sandbox_registry.cpp" "$ROOT/src/game/addon_manifest.cpp" \
  "$ROOT/src/game/addon_package_archive.cpp" \
  "$ROOT/tests/addon_package_archive_test.cpp" -o "$OUT"
"$OUT"
echo "Addon package archive tests passed."
