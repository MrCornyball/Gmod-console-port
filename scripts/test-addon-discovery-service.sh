#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="/tmp/addon-discovery-service-test"
c++ -std=c++14 -Wall -Wextra -Werror -I"$ROOT/src" \
  "$ROOT/src/game/sandbox_registry.cpp" "$ROOT/src/game/addon_manifest.cpp" \
  "$ROOT/src/game/addon_catalog_model.cpp" "$ROOT/src/game/addon_discovery_service.cpp" \
  "$ROOT/tests/addon_discovery_service_test.cpp" -o "$OUT"
"$OUT"
echo "Addon discovery service tests passed."
