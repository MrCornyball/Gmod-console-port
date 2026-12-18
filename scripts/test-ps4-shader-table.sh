#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

printf '\\x01\\x02\\x03\\x04' > "$tmp/vertex.bin"
printf '\\x10\\x20\\x30' > "$tmp/fragment.bin"
python3 "$ROOT/scripts/generate-ps4-shader-table.py" \
  "$tmp/vertex.bin" "$tmp/fragment.bin" "$tmp/shader_table.cpp"

grep -Fq '"world_solid/v_1.vert"' "$tmp/shader_table.cpp"
grep -Fq '"world_solid/f_1.frag"' "$tmp/shader_table.cpp"
grep -Fq 'sizeof(g_world_shader_0)' "$tmp/shader_table.cpp"
grep -Fq 'sizeof(g_world_shader_1)' "$tmp/shader_table.cpp"
grep -Fq 'scePrecompiledShaderEntries[]' "$tmp/shader_table.cpp"

cxx="${CXX:-c++}"
"$cxx" -std=c++14 -Wall -Wextra -Werror -fsyntax-only "$tmp/shader_table.cpp"
echo "PS4 custom shader table generation test passed."
