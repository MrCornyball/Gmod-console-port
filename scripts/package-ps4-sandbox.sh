#!/usr/bin/env bash
set -euo pipefail
: "${OO_PS4_TOOLCHAIN:?OpenOrbis toolchain is required}"
: "${PS4_MAP_BSP:?Set PS4_MAP_BSP to the gm_construct.bsp file}"
PS4_ICON_PNG="${PS4_ICON_PNG:-$RUNNER_TEMP/ps4-sandbox-icon.png}"
: "${PS4_SHADER_TABLE_CPP:?Set PS4_SHADER_TABLE_CPP to generated ps4_custom_shader_table.cpp}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
RUNNER_TEMP="${RUNNER_TEMP:-/tmp}"
[[ -s "$PS4_MAP_BSP" ]] || { echo "Map BSP not found: $PS4_MAP_BSP" >&2; exit 1; }
if [[ ! -s "$PS4_ICON_PNG" ]]; then
  if [[ -n "${PS4_ICON_PNG:-}" ]]; then
    echo "Icon PNG not found: $PS4_ICON_PNG" >&2; exit 1
  fi
  python3 "$ROOT/scripts/generate-ps4-icon.py" "$PS4_ICON_PNG"
fi
[[ -s "$PS4_SHADER_TABLE_CPP" ]] || { echo "Shader table not found: $PS4_SHADER_TABLE_CPP" >&2; exit 1; }

python3 - "$PS4_MAP_BSP" "$PS4_ICON_PNG" "$PS4_SHADER_TABLE_CPP" <<'PY'
import pathlib
import struct
import sys

map_path, icon_path, shader_path = map(pathlib.Path, sys.argv[1:])
with map_path.open("rb") as stream:
    header = stream.read(8)
if len(header) != 8 or header[:4] != b"VBSP":
    raise SystemExit("Map is not a Source BSP file (missing VBSP header)")
version = struct.unpack_from("<i", header, 4)[0]
if version != 20:
    raise SystemExit(f"Expected Source BSP version 20, found {version}")
with icon_path.open("rb") as stream:
    png = stream.read(24)
if len(png) != 24 or png[:8] != b"\x89PNG\r\n\x1a\n" or png[12:16] != b"IHDR":
    raise SystemExit("Icon is not a valid PNG")
width, height = struct.unpack_from(">II", png, 16)
if (width, height) != (512, 512):
    raise SystemExit(f"PS4 icon must be 512x512, got {width}x{height}")
shader_source = shader_path.read_text(encoding="utf-8")
for entry in ("world_solid/v_1.vert", "world_solid/f_1.frag"):
    if entry not in shader_source:
        raise SystemExit(f"Custom shader table is missing {entry}")
print(f"Validated BSP v{version}, 512x512 icon, and custom shader entries.")
PY

# Re-link with the custom shader table so the named 3D shader binaries are
# embedded in the executable before package creation.
export PS4_SHADER_TABLE_CPP
bash "$ROOT/scripts/build-ps4-sandbox-executable.sh"

pkgroot="$RUNNER_TEMP/ps4-sandbox-pkg"
rm -rf "$pkgroot"
mkdir -p "$pkgroot/sce_sys" "$pkgroot/maps"
cp "$RUNNER_TEMP/ps4-sandbox-executable/eboot.bin" "$pkgroot/eboot.bin"
cp "$PS4_MAP_BSP" "$pkgroot/maps/gm_construct.bsp"
cp "$PS4_ICON_PNG" "$pkgroot/sce_sys/icon0.png"

pkgtool="$OO_PS4_TOOLCHAIN/bin/linux/PkgTool.Core"
create_gp4="$OO_PS4_TOOLCHAIN/bin/linux/create-gp4"
[[ -x "$pkgtool" && -x "$create_gp4" ]] || {
  echo "OpenOrbis PkgTool.Core/create-gp4 not found" >&2; exit 1;
}

"$pkgtool" sfo_new "$pkgroot/sce_sys/param.sfo"
"$pkgtool" sfo_setentry "$pkgroot/sce_sys/param.sfo" APP_TYPE --type Integer --maxsize 4 --value 1
"$pkgtool" sfo_setentry "$pkgroot/sce_sys/param.sfo" APP_VER --type Utf8 --maxsize 8 --value '1.00'
"$pkgtool" sfo_setentry "$pkgroot/sce_sys/param.sfo" ATTRIBUTE --type Integer --maxsize 18 --value 0
"$pkgtool" sfo_setentry "$pkgroot/sce_sys/param.sfo" CATEGORY --type Utf8 --maxsize 4 --value 'gde'
"$pkgtool" sfo_setentry "$pkgroot/sce_sys/param.sfo" FORMAT --type Utf8 --maxsize 4 --value 'obs'
"$pkgtool" sfo_setentry "$pkgroot/sce_sys/param.sfo" CONTENT_ID --type Utf8 --maxsize 48 --value 'IV0000-SBX000001_00-SOURCEBOXPS40001'
"$pkgtool" sfo_setentry "$pkgroot/sce_sys/param.sfo" DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
"$pkgtool" sfo_setentry "$pkgroot/sce_sys/param.sfo" SYSTEM_VER --type Integer --maxsize 4 --value 1020
"$pkgtool" sfo_setentry "$pkgroot/sce_sys/param.sfo" TITLE --type Utf8 --maxsize 128 --value 'Source Sandbox'
"$pkgtool" sfo_setentry "$pkgroot/sce_sys/param.sfo" TITLE_ID --type Utf8 --maxsize 12 --value 'SBX000001'
"$pkgtool" sfo_setentry "$pkgroot/sce_sys/param.sfo" VERSION --type Utf8 --maxsize 8 --value '1.00'

(
  cd "$pkgroot"
  "$create_gp4" -out sandbox.gp4 --content-id=IV0000-SBX000001_00-SOURCEBOXPS40001 \
    --files "eboot.bin maps/gm_construct.bsp sce_sys/param.sfo sce_sys/icon0.png"
  "$pkgtool" pkg_build sandbox.gp4 .
)
find "$pkgroot" -maxdepth 1 -name '*.pkg' -type f -print -quit | grep -q .
echo "PS4 sandbox package generated under $pkgroot"
