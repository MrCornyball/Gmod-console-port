#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="${TMPDIR:-/tmp}/ps4-sandbox-bsp-test"
mkdir -p "$BUILD_DIR"
CXX="${CXX:-c++}"
"$CXX" -std=c++14 -Wall -Wextra -Werror -pedantic "$ROOT/src/engine/bsp/bsp_reader.cpp" "$ROOT/tests/bsp_reader_test.cpp" -o "$BUILD_DIR/bsp_reader_test"
"$BUILD_DIR/bsp_reader_test"
echo "BSP reader unit tests passed."
