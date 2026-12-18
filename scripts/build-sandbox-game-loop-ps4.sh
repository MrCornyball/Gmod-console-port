#!/usr/bin/env bash
set -euo pipefail
: "${OO_PS4_TOOLCHAIN:?OpenOrbis toolchain is required}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
compiler="$(command -v clang++ || true)"
[[ -n "$compiler" ]] || { echo "clang++ compiler frontend missing from PATH" >&2; exit 1; }
out="${RUNNER_TEMP:-/tmp}/sandbox-game-loop-ps4"
mkdir -p "$out"
flags=(-fPIC --target=x86_64-pc-freebsd12-elf -U__FreeBSD__ -isysroot "$OO_PS4_TOOLCHAIN"
  -isystem "$OO_PS4_TOOLCHAIN/include" -isystem /usr/lib/llvm-14/include/c++/v1
  -include stdlib.h -include pthread.h -std=c++14 -O2 -Wall -Wextra -Werror
  -D_POSIX_C_SOURCE=200112L -D_LIBCPP_HAS_THREAD_API_PTHREAD -DPLATFORM_PS4 -DPS4 -DPOSIX -DLINUX -DGNUC -D_LINUX)
for unit in sandbox_registry spawn_service spawn_menu_model spawn_menu_controller sandbox_world physics_gun physics_gun_controller player_controller sandbox_game_loop; do
  "$compiler" "${flags[@]}" -c "$ROOT/src/game/$unit.cpp" -o "$out/$unit.o"
done
ar rcs "$out/libsandbox_game_loop_ps4.a" "$out"/*.o
echo "Sandbox game loop compiled for the PS4 target."
