#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${TMPDIR:-/tmp}/ps4-addon-install-discovery-integration-test"
"${CXX:-c++}" -std=c++14 -Wall -Wextra -Werror -pedantic -I"$ROOT/src" \
  "$ROOT/src/game/sandbox_registry.cpp" "$ROOT/src/game/addon_manifest.cpp" \
  "$ROOT/src/game/addon_installer.cpp" \
  "$ROOT/src/platform/ps4/ps4_addon_sha256.cpp" \
  "$ROOT/src/platform/ps4/ps4_addon_storage.cpp" \
  "$ROOT/src/platform/ps4/ps4_installed_addon_source.cpp" \
  "$ROOT/tests/ps4_addon_install_discovery_integration_test.cpp" -o "$OUT"
"$OUT"
echo "PS4 addon install/discovery integration test passed."
