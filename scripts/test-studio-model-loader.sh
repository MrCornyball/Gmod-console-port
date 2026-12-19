#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${TMPDIR:-/tmp}/studio-model-loader-test"
"${CXX:-c++}" -std=c++14 -Wall -Wextra -Werror -pedantic \
  "$ROOT/src/engine/studio/studio_model_loader.cpp" \
  "$ROOT/tests/studio_model_loader_test.cpp" -o "$OUT"
"$OUT"
echo "Source studio model loader tests passed."
