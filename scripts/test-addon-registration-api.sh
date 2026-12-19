#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="/tmp/addon-registration-api-test"
c++ -std=c++14 -Wall -Wextra -Werror -I"$ROOT/src" \
  "$ROOT/src/game/sandbox_registry.cpp" \
  "$ROOT/src/game/addon_registration_api.cpp" \
  "$ROOT/tests/addon_registration_api_test.cpp" -o "$OUT"
"$OUT"
echo "Addon registration API tests passed."
