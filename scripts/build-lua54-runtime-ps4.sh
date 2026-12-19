#!/usr/bin/env bash
set -euo pipefail
: "${OO_PS4_TOOLCHAIN:?OpenOrbis toolchain is required}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SOURCE="$ROOT/build/third_party/lua-5.4.9/src"
[[ -f "$SOURCE/lua.h" ]] || { echo "Run scripts/prepare-lua54.sh first" >&2; exit 1; }
compiler="$(command -v clang || true)"
[[ -n "$compiler" ]] || { echo "clang C compiler missing from PATH" >&2; exit 1; }
out="${RUNNER_TEMP:-/tmp}/lua54-runtime-ps4"
mkdir -p "$out"
flags=(--target=x86_64-pc-freebsd12-elf -U__FreeBSD__ -isysroot "$OO_PS4_TOOLCHAIN"
  -isystem "$OO_PS4_TOOLCHAIN/include" -std=c99 -O2 -Wall -Wextra -Werror
  -D_POSIX_C_SOURCE=200112L -DLUA_USE_POSIX -DLUA_USE_DLOPEN=0)
sources=(lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes
  lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib ltablib
  lstrlib lmathlib lutf8lib)
objects=()
for name in "${sources[@]}"; do
  object="$out/$name.o"
  "$compiler" "${flags[@]}" -I"$SOURCE" -c "$SOURCE/$name.c" -o "$object"
  objects+=("$object")
done
ar rcs "$out/liblua54_sandbox.a" "${objects[@]}"
"$ROOT/scripts/prepare-lua54.sh" >/dev/null
echo "Lua 5.4.9 sandbox library compiled for PS4."
