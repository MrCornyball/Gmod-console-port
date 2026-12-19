#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="/tmp/addon-catalog-controller-test"
c++ -std=c++14 -Wall -Wextra -Werror -I"$ROOT/src" \
  "$ROOT/src/game/sandbox_registry.cpp" "$ROOT/src/game/addon_manifest.cpp" \
  "$ROOT/src/game/addon_catalog_model.cpp" "$ROOT/src/game/addon_catalog_controller.cpp" \
  "$ROOT/tests/addon_catalog_controller_test.cpp" -o "$OUT"
"$OUT"
echo "Addon catalog controller tests passed."
