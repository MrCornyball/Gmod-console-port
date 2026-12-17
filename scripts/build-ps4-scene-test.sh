#!/usr/bin/env bash
set -euo pipefail
fail(){ printf 'BUILD BLOCKED: %s\n' "$1" >&2; exit 1; }
: "${GITHUB_WORKSPACE:?GITHUB_WORKSPACE is required}"
: "${OO_PS4_TOOLCHAIN:?OO_PS4_TOOLCHAIN must point to an installed OpenOrbis PS4 toolchain}"
[[ -d "$OO_PS4_TOOLCHAIN/samples/graphics" ]] || fail "OpenOrbis graphics sample not found."
[[ -x "$OO_PS4_TOOLCHAIN/bin/linux/PkgTool.Core" ]] || fail "PkgTool.Core missing."
[[ -x "$OO_PS4_TOOLCHAIN/bin/linux/create-gp4" ]] || fail "create-gp4 missing."
[[ -x "$OO_PS4_TOOLCHAIN/bin/linux/create-fself" ]] || fail "create-fself missing."
command -v clang >/dev/null 2>&1 || fail "clang missing."
command -v clang++ >/dev/null 2>&1 || fail "clang++ missing."
command -v ld.lld >/dev/null 2>&1 || fail "ld.lld missing."
command -v make >/dev/null 2>&1 || fail "make missing."
work_dir="$(mktemp -d)"; trap 'rm -rf "$work_dir"' EXIT
project_dir="$work_dir/graphics"
cp -a "$OO_PS4_TOOLCHAIN/samples/graphics" "$project_dir"
mkdir -p "$work_dir/_common"
cp "$OO_PS4_TOOLCHAIN/samples/_common/log.h" "$work_dir/_common/log.h"
cp "$OO_PS4_TOOLCHAIN/samples/_common/graphics.h" "$work_dir/_common/graphics.h"
cp "$OO_PS4_TOOLCHAIN/samples/_common/graphics.cpp" "$work_dir/_common/graphics.cpp"
# Expose the active VideoOut framebuffer for fast direct pixel writes.
python3 - "$work_dir/_common/graphics.h" "$work_dir/_common/graphics.cpp" <<'PY'
import pathlib, sys
header = pathlib.Path(sys.argv[1])
source = pathlib.Path(sys.argv[2])
h = header.read_text()
needle = "\tvoid DrawPixel(int x, int y, Color color);"
assert needle in h
header.write_text(h.replace(needle, "\tuint32_t* GetActiveFrameBuffer();\n" + needle, 1))
c = source.read_text()
needle = "void Scene2D::DrawPixel(int x, int y, Color color)"
assert needle in c
source.write_text(c.replace(needle, "uint32_t* Scene2D::GetActiveFrameBuffer() { return (uint32_t *)this->frameBuffers[this->activeFrameBufferIdx]; }\n\n" + needle, 1))
PY
cp "$GITHUB_WORKSPACE/src/ps4_scene_test/main.cpp" "$project_dir/graphics/main.cpp"
cp "$GITHUB_WORKSPACE/src/platform/ps4/ps4_input.hpp" "$project_dir/graphics/ps4_input.hpp"
cp "$GITHUB_WORKSPACE/src/platform/ps4/ps4_input.cpp" "$project_dir/graphics/ps4_input.cpp"
sed -i \
 -e 's/^TITLE[[:space:]]*:=[[:space:]]*.*/TITLE       := GMod PS4 Software 3D Scene Test/' \
 -e 's/^TITLE_ID[[:space:]]*:=[[:space:]]*.*/TITLE_ID    := TSTP00003/' \
 -e 's/^CONTENT_ID[[:space:]]*:=[[:space:]]*.*/CONTENT_ID  := IV0000-TSTP00003_00-GMODPS4SCENE0001/' \
 -e 's/^LIBS[[:space:]]*:=[[:space:]]*.*/LIBS        := -lc -lm -lkernel -lc++ -lSceVideoOut -lScePad -lSceUserService/' \
 "$project_dir/Makefile"
title_id="$(sed -n 's/^TITLE_ID[[:space:]]*:=[[:space:]]*//p' "$project_dir/Makefile")"
[[ "$title_id" =~ ^[A-Z]{4}[0-9]{5}$ ]] || fail "Invalid PS4 TITLE_ID: $title_id (expected four letters followed by five digits)."
make -C "$project_dir"
pkg="$(find "$project_dir" -maxdepth 1 -type f -name '*.pkg' -print -quit)"
[[ -n "$pkg" && -s "$pkg" ]] || fail "Build completed without producing a PKG."
"$OO_PS4_TOOLCHAIN/bin/linux/PkgTool.Core" pkg_validate "$pkg" || fail "OpenOrbis package validation failed."
mkdir -p "$GITHUB_WORKSPACE/artifacts"
cp "$pkg" "$GITHUB_WORKSPACE/artifacts/GMod-PS4-Software-3D-Scene-Test.pkg"
printf 'Created %s\n' "$GITHUB_WORKSPACE/artifacts/GMod-PS4-Software-3D-Scene-Test.pkg"
printf 'NOTE: Software 3D renderer prototype only; not Garry\x27s Mod or Source Engine.\n'
