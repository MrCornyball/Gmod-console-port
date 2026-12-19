#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="/tmp/addon-download-service-test"
c++ -std=c++14 -Wall -Wextra -Werror -I"$ROOT/src" \
  "$ROOT/src/game/sandbox_registry.cpp" "$ROOT/src/game/addon_manifest.cpp" \
  "$ROOT/src/game/addon_installer.cpp" "$ROOT/src/game/addon_catalog_model.cpp" \
  "$ROOT/src/game/addon_download_service.cpp" \
  "$ROOT/tests/addon_download_service_test.cpp" -o "$OUT"
"$OUT"
echo "Addon download service tests passed."
