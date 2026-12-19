#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="/tmp/addon-script-load-service-test"
c++ -std=c++14 -Wall -Wextra -Werror -I"$ROOT/src" \
  "$ROOT/src/game/sandbox_registry.cpp" \
  "$ROOT/src/game/addon_registration_api.cpp" \
  "$ROOT/src/game/addon_manifest.cpp" \
  "$ROOT/src/game/addon_catalog_model.cpp" \
  "$ROOT/src/game/addon_script_load_service.cpp" \
  "$ROOT/tests/addon_script_load_service_test.cpp" -o "$OUT"
"$OUT"
echo "Addon script load service tests passed."
