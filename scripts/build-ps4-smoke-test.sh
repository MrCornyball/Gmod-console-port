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

# The upstream sample keeps its source in a nested directory named after the
# sample. Rename that directory to match this project's package name.
mv "$project_dir/hello_world" "$project_dir/gmod_ps4_smoke"
cp "$GITHUB_WORKSPACE/src/ps4_smoke_test/main.cpp" "$project_dir/gmod_ps4_smoke/main.cpp"

# Give the test package its own title identity, rather than reusing the
# upstream sample's BREW00083 identity.
sed -i \
  -e 's/^TITLE[[:space:]]*:=[[:space:]]*.*/TITLE       := GMod PS4 Smoke Test/' \
  -e 's/^TITLE_ID[[:space:]]*:=[[:space:]]*.*/TITLE_ID    := FR3D00001/' \
  -e 's/^CONTENT_ID[[:space:]]*:=[[:space:]]*.*/CONTENT_ID  := IV0000-FR3D00001_00-GMODPS4SMOKE0001/' \
  "$project_dir/Makefile"

make -C "$project_dir"

pkg="$(find "$project_dir" -maxdepth 1 -type f -name '*.pkg' -print -quit)"
[[ -n "$pkg" && -s "$pkg" ]] || fail "Build completed without producing a PKG."

mkdir -p "$GITHUB_WORKSPACE/artifacts"
cp "$pkg" "$GITHUB_WORKSPACE/artifacts/GMod-PS4-Smoke-Test.pkg"
printf 'Created %s\n' "$GITHUB_WORKSPACE/artifacts/GMod-PS4-Smoke-Test.pkg"
printf 'NOTE: This is a generic OpenOrbis smoke-test app, not Garry\x27s Mod.\n'
