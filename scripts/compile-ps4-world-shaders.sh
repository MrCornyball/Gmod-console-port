#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
: "${PIGLET_SHADER_COMPILER_DIR:?Set this to the compiler/ directory of sleirsgoevy/piglet-shaders}"
compiler="$PIGLET_SHADER_COMPILER_DIR/compile.sh"
[[ -x "$compiler" ]] || { echo "Piglet compile.sh is missing or not executable: $compiler" >&2; exit 1; }
out="${PIGLET_SHADER_OUTPUT_DIR:-$ROOT/build/ps4-shaders}"
mkdir -p "$out"
bash "$compiler" \
  "$ROOT/assets/shaders/ps4/world_solid.vert" \
  "$ROOT/assets/shaders/ps4/world_solid.frag" \
  "$out/world_solid.vert.bin" \
  "$out/world_solid.frag.bin"
test -s "$out/world_solid.vert.bin"
test -s "$out/world_solid.frag.bin"
echo "Generated experimental Piglet binaries in $out"
echo "These binaries still need to be registered in scePrecompiledShaderEntries for the PS4 application."
