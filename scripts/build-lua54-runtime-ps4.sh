#!/usr/bin/env bash
set -euo pipefail
: "${OO_PS4_TOOLCHAIN:?OpenOrbis toolchain is required}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
bash "$ROOT/scripts/prepare-lua54.sh" >/dev/null
SOURCE="$ROOT/build/third_party/lua-5.4.9/src"
compiler="$(command -v clang || true)"
cxx="$(command -v clang++ || true)"
[[ -n "$compiler" && -n "$cxx" ]] || { echo "clang/clang++ compiler frontend missing from PATH" >&2; exit 1; }
out="${RUNNER_TEMP:-/tmp}/lua54-runtime-ps4"
mkdir -p "$out"
cflags=(-fPIC --target=x86_64-pc-freebsd12-elf -U__FreeBSD__ -isysroot "$OO_PS4_TOOLCHAIN"
  -isystem "$OO_PS4_TOOLCHAIN/include" -std=c99 -O2 -Wall -Wextra
  -D_POSIX_C_SOURCE=200112L)
cxxflags=(-fPIC --target=x86_64-pc-freebsd12-elf -U__FreeBSD__ -isysroot "$OO_PS4_TOOLCHAIN"
  -isystem "$OO_PS4_TOOLCHAIN/include" -isystem /usr/lib/llvm-14/include/c++/v1
  -include stdlib.h -include pthread.h -std=c++14 -O2 -Wall -Wextra -Werror
  -D_POSIX_C_SOURCE=200112L -D_LIBCPP_HAS_THREAD_API_PTHREAD -D__DEFINED_max_align_t
  -DPLATFORM_PS4 -DPS4 -DPOSIX -DLINUX -DGNUC -D_LINUX)
sources=(lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes
  lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib ltablib
  lstrlib lmathlib lutf8lib)
objects=()
for name in "${sources[@]}"; do
  object="$out/$name.o"
  "$compiler" "${cflags[@]}" -I"$SOURCE" -c "$SOURCE/$name.c" -o "$object"
  objects+=("$object")
done
"$cxx" "${cxxflags[@]}" -I"$SOURCE" -I"$ROOT/src" \
  -c "$ROOT/src/game/lua_addon_script_runtime.cpp" -o "$out/lua_addon_script_runtime.o"
objects+=("$out/lua_addon_script_runtime.o")
ar rcs "$out/liblua54_sandbox.a" "${objects[@]}"
echo "Lua 5.4.9 and restricted addon runtime compiled for PS4."
