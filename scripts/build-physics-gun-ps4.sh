#!/usr/bin/env bash
set -euo pipefail
: "${OO_PS4_TOOLCHAIN:?OpenOrbis toolchain is required}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
compiler="$(command -v clang++ || true)"
[[ -n "$compiler" ]] || { echo "clang++ compiler frontend missing from PATH" >&2; exit 1; }
out="${RUNNER_TEMP:-/tmp}/physics-gun-ps4"
mkdir -p "$out"
flags=(-fPIC --target=x86_64-pc-freebsd12-elf -U__FreeBSD__ -isysroot "$OO_PS4_TOOLCHAIN"
  -isystem "$OO_PS4_TOOLCHAIN/include" -isystem /usr/lib/llvm-14/include/c++/v1
  -include stdlib.h -include pthread.h -std=c++14 -O2 -Wall -Wextra -Werror
  -D_POSIX_C_SOURCE=200112L -D_LIBCPP_HAS_THREAD_API_PTHREAD -DPLATFORM_PS4 -DPS4 -DPOSIX -DLINUX -DGNUC -D_LINUX)
"$compiler" "${flags[@]}" -c "$ROOT/src/game/sandbox_registry.cpp" -o "$out/sandbox_registry.o"
"$compiler" "${flags[@]}" -c "$ROOT/src/game/spawn_service.cpp" -o "$out/spawn_service.o"
"$compiler" "${flags[@]}" -c "$ROOT/src/game/sandbox_world.cpp" -o "$out/sandbox_world.o"
"$compiler" "${flags[@]}" -c "$ROOT/src/game/physics_gun.cpp" -o "$out/physics_gun.o"
ar rcs "$out/libphysics_gun_ps4.a" "$out/sandbox_registry.o" "$out/spawn_service.o" "$out/sandbox_world.o" "$out/physics_gun.o"
echo "Physics gun system compiled for the PS4 target."
