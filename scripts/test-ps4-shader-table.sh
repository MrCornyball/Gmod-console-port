#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

python3 - "$tmp" <<'PY'
import pathlib, sys
root = pathlib.Path(sys.argv[1])
(root / "vertex.bin").write_bytes(bytes(range(128)))
(root / "fragment.bin").write_bytes(bytes(range(96)))
PY
python3 "$ROOT/scripts/generate-ps4-shader-table.py" \
  "$tmp/vertex.bin" "$tmp/fragment.bin" "$tmp/shader_table.cpp"

grep -Fq '"world_solid/v_1.vert"' "$tmp/shader_table.cpp"
grep -Fq '"world_solid/f_1.frag"' "$tmp/shader_table.cpp"
grep -Fq 'sizeof(g_world_shader_0)' "$tmp/shader_table.cpp"
grep -Fq 'sizeof(g_world_shader_1)' "$tmp/shader_table.cpp"
grep -Fq 'scePrecompiledShaderEntries[]' "$tmp/shader_table.cpp"

cxx="${CXX:-c++}"
"$cxx" -std=c++14 -Wall -Wextra -Werror -fsyntax-only "$tmp/shader_table.cpp"
# Reject placeholder blobs that previously passed despite not being shader modules.
printf '\\x01\\x02\\x03\\x04' > "$tmp/invalid.bin"
if python3 "$ROOT/scripts/generate-ps4-shader-table.py" \\
  "$tmp/invalid.bin" "$tmp/fragment.bin" "$tmp/invalid.cpp" >/dev/null 2>&1; then
  echo "Expected placeholder shader rejection" >&2
  exit 1
fi
echo "PS4 custom shader table generation and placeholder rejection tests passed."
