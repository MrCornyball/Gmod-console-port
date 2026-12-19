#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${TMPDIR:-/tmp}/addon-local-package-importer-test"
"${CXX:-c++}" -std=c++14 -Wall -Wextra -Werror -pedantic -I"$ROOT/src" \
  "$ROOT/src/game/sandbox_registry.cpp" \
  "$ROOT/src/game/addon_manifest.cpp" \
  "$ROOT/src/game/addon_catalog_model.cpp" \
  "$ROOT/src/game/addon_package_archive.cpp" \
  "$ROOT/src/game/addon_installer.cpp" \
  "$ROOT/src/game/addon_local_package_importer.cpp" \
  "$ROOT/tests/addon_local_package_importer_test.cpp" -o "$OUT"
"$OUT"
echo "Local addon package importer tests passed."
