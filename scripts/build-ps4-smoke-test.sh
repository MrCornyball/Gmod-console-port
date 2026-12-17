#!/usr/bin/env bash
set -euo pipefail

fail() {
  printf 'BUILD BLOCKED: %s\n' "$1" >&2
  exit 1
}

: "${GITHUB_WORKSPACE:?GITHUB_WORKSPACE is required}"
: "${OO_PS4_TOOLCHAIN:?OO_PS4_TOOLCHAIN must point to an installed OpenOrbis PS4 toolchain}"

[[ -d "$OO_PS4_TOOLCHAIN/samples/hello_world" ]] || fail "OpenOrbis hello_world sample not found under $OO_PS4_TOOLCHAIN/samples."
[[ -x "$OO_PS4_TOOLCHAIN/bin/linux/PkgTool.Core" ]] || fail "PkgTool.Core missing or not executable; install the Linux OpenOrbis toolchain release and its .NET runtime dependency."
[[ -x "$OO_PS4_TOOLCHAIN/bin/linux/create-gp4" ]] || fail "create-gp4 missing or not executable."
[[ -x "$OO_PS4_TOOLCHAIN/bin/linux/create-fself" ]] || fail "create-fself missing or not executable."
command -v clang >/dev/null 2>&1 || fail "clang is missing."
command -v clang++ >/dev/null 2>&1 || fail "clang++ is missing."
command -v ld.lld >/dev/null 2>&1 || fail "ld.lld is missing."
command -v make >/dev/null 2>&1 || fail "make is missing."

work_dir="$(mktemp -d)"
trap 'rm -rf "$work_dir"' EXIT

project_dir="$work_dir/gmod_ps4_smoke"
cp -a "$OO_PS4_TOOLCHAIN/samples/hello_world" "$project_dir"
mkdir -p "$work_dir/_common"
cp "$OO_PS4_TOOLCHAIN/samples/_common/log.h" "$work_dir/_common/log.h"

mv "$project_dir/hello_world" "$project_dir/gmod_ps4_smoke"
cp "$GITHUB_WORKSPACE/src/ps4_smoke_test/main.cpp" "$project_dir/gmod_ps4_smoke/main.cpp"
cp "$GITHUB_WORKSPACE/src/platform/ps4/ps4_input.hpp" "$project_dir/gmod_ps4_smoke/ps4_input.hpp"
cp "$GITHUB_WORKSPACE/src/platform/ps4/ps4_input.cpp" "$project_dir/gmod_ps4_smoke/ps4_input.cpp"

sed -i \
  -e 's/^TITLE[[:space:]]*:=[[:space:]]*.*/TITLE       := GMod PS4 Controller Input Test/' \
  -e 's/^TITLE_ID[[:space:]]*:=[[:space:]]*.*/TITLE_ID    := TSTP00001/' \
  -e 's/^CONTENT_ID[[:space:]]*:=[[:space:]]*.*/CONTENT_ID  := IV0000-TSTP00001_00-GMODPS4INPUT0001/' \
  -e 's/^LIBS[[:space:]]*:=[[:space:]]*.*/LIBS        := -lc -lkernel -lc++ -lScePad -lSceUserService/' \
  "$project_dir/Makefile"

title_id="$(sed -n 's/^TITLE_ID[[:space:]]*:=[[:space:]]*//p' "$project_dir/Makefile")"
[[ "$title_id" =~ ^[A-Z]{4}[0-9]{5}$ ]] || fail "Invalid PS4 TITLE_ID: $title_id (expected four letters followed by five digits)."
make -C "$project_dir"

pkg="$(find "$project_dir" -maxdepth 1 -type f -name '*.pkg' -print -quit)"
[[ -n "$pkg" && -s "$pkg" ]] || fail "Build completed without producing a PKG."
"$OO_PS4_TOOLCHAIN/bin/linux/PkgTool.Core" pkg_validate "$pkg" || fail "OpenOrbis package validation failed."

mkdir -p "$GITHUB_WORKSPACE/artifacts"
cp "$pkg" "$GITHUB_WORKSPACE/artifacts/GMod-PS4-Controller-Input-Test.pkg"
printf 'Created %s\n' "$GITHUB_WORKSPACE/artifacts/GMod-PS4-Controller-Input-Test.pkg"
printf 'NOTE: This is a generic OpenOrbis controller-input test app, not Garry\x27s Mod.\n'
