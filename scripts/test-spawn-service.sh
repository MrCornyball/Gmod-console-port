#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="/tmp/spawn-service-test"
c++ -std=c++14 -Wall -Wextra -Werror -I"$ROOT/src" \
  "$ROOT/src/game/sandbox_registry.cpp" "$ROOT/src/game/spawn_service.cpp" \
  "$ROOT/tests/spawn_service_test.cpp" -o "$OUT"
"$OUT"
echo "Spawn service tests passed."
