#!/usr/bin/env bash
set -euo pipefail
: "${OO_PS4_TOOLCHAIN:?OpenOrbis toolchain is required}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
compiler="$(command -v clang++ || true)"
[[ -n "$compiler" ]] || { echo "clang++ compiler frontend missing from PATH" >&2; exit 1; }
out="${RUNNER_TEMP:-/tmp}/ps4-bsp-map-loader"
mkdir -p "$out"
flags=(-fPIC --target=x86_64-pc-freebsd12-elf -U__FreeBSD__ -isysroot "$OO_PS4_TOOLCHAIN"
  -isystem "$OO_PS4_TOOLCHAIN/include" -isystem /usr/lib/llvm-14/include/c++/v1
  -include stdlib.h -include pthread.h -std=c++14 -O2 -Wall -Wextra -Werror
  -D_POSIX_C_SOURCE=200112L -D_LIBCPP_HAS_THREAD_API_PTHREAD
  -DPLATFORM_PS4 -DPS4 -DPOSIX -DLINUX -DGNUC -D_LINUX)
"$compiler" "${flags[@]}" -c "$ROOT/src/engine/bsp/bsp_map_loader.cpp" -o "$out/bsp_map_loader.o"
"$compiler" "${flags[@]}" -c "$ROOT/src/platform/ps4/ps4_bsp_file_source.cpp" -o "$out/ps4_bsp_file_source.o"
ar rcs "$out/libps4_bsp_map_loader.a" "$out/bsp_map_loader.o" "$out/ps4_bsp_file_source.o"
echo "PS4 BSP map loader compiled."
