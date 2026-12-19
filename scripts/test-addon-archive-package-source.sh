#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="/tmp/addon-archive-package-source-test"
c++ -std=c++14 -Wall -Wextra -Werror -I"$ROOT/src" \
  "$ROOT/src/game/sandbox_registry.cpp" "$ROOT/src/game/addon_manifest.cpp" \
  "$ROOT/src/game/addon_package_archive.cpp" \
  "$ROOT/src/game/addon_archive_package_source.cpp" \
  "$ROOT/tests/addon_archive_package_source_test.cpp" -o "$OUT"
"$OUT"
echo "Addon archive package source tests passed."
