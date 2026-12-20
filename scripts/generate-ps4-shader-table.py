#!/usr/bin/env python3
"""Generate an OpenOrbis-compatible scePrecompiledShaderEntries table."""
import hashlib
import pathlib
import sys

if len(sys.argv) != 4:
    raise SystemExit("usage: generate-ps4-shader-table.py <vertex.bin> <fragment.bin> <output.cpp>")

items = [
    ("world_solid/v_1.vert", pathlib.Path(sys.argv[1])),
    ("world_solid/f_1.frag", pathlib.Path(sys.argv[2])),
]
out = pathlib.Path(sys.argv[3])
lines = [
    '// Piglet PSSL signatures verified by generate-ps4-shader-table.py.',
    '#include <stdint.h>',
    '',
    'struct ShaderBlobAbi {',
    '    const char* ident;',
    '    uint8_t hash[16];',
    '    uint64_t len;',
    '    const uint8_t* code;',
    '};',
    '',
]
entries = []
for index, (name, path) in enumerate(items):
    data = path.read_bytes()
    # Piglet shader modules are structured PSSL binaries, not arbitrary non-empty blobs.
    # Even a minimal module must be substantially larger than a dummy test byte string.
    if len(data) < 64:
        raise SystemExit(f"shader binary is too small to be a PSSL module ({len(data)} bytes): {path}")
    if data[36:40] != b"Shrd" or b"OrbShdr\x00" not in data:
        raise SystemExit(f"shader binary is missing the Piglet PSSL Shdr/OrbShdr signature: {path}")
    digest = hashlib.md5(data).digest()
    symbol = f"g_world_shader_{index}"
    lines.append(f"static const uint8_t {symbol}[] = {{")
    for start in range(0, len(data), 12):
        chunk = data[start:start + 12]
        lines.append("    " + ", ".join(f"0x{byte:02x}" for byte in chunk) + ",")
    lines.append("};")
    hash_text = ", ".join(f"0x{byte:02x}" for byte in digest)
    entries.append(f'    {{"{name}", {{{hash_text}}}, sizeof({symbol}), {symbol}}}')
lines += [
    '',
    'extern "C" {',
    'ShaderBlobAbi scePrecompiledShaderEntries[] = {',
    ',\n'.join(entries) + ',',
    '    {nullptr, {0}, 0, nullptr}',
    '};',
    '}',
    '',
]
out.parent.mkdir(parents=True, exist_ok=True)
out.write_text("\n".join(lines), encoding="utf-8")
print(f"Generated {out} with {len(items)} custom shader entries.")
