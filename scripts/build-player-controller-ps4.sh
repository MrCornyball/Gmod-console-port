#!/usr/bin/env bash
set -euo pipefail
: "${OO_PS4_TOOLCHAIN:?OpenOrbis toolchain is required}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
compiler="$(command -v clang++ || true)"
[[ -n "$compiler" ]] || { echo "clang++ compiler frontend missing from PATH" >&2; exit 1; }
out="${RUNNER_TEMP:-/tmp}/player-controller-ps4"
mkdir -p "$out"
"$compiler" -fPIC --target=x86_64-pc-freebsd12-elf -U__FreeBSD__ -isysroot "$OO_PS4_TOOLCHAIN" \
  -isystem "$OO_PS4_TOOLCHAIN/include" -isystem /usr/lib/llvm-14/include/c++/v1 \
  -include stdlib.h -include pthread.h -std=c++14 -O2 -Wall -Wextra -Werror \
  -D_POSIX_C_SOURCE=200112L -D_LIBCPP_HAS_THREAD_API_PTHREAD -DPLATFORM_PS4 -DPS4 -DPOSIX -DLINUX -DGNUC -D_LINUX \
  -c "$ROOT/src/game/player_controller.cpp" -o "$out/player_controller.o"
"$compiler" --target=x86_64-pc-freebsd12-elf -U__FreeBSD__ -isysroot "$OO_PS4_TOOLCHAIN" \
    -isystem "$OO_PS4_TOOLCHAIN/include" -isystem /usr/lib/llvm-14/include/c++/v1 \
    -include stdlib.h -include pthread.h -std=c++14 -O2 -Wall -Wextra -Werror \
    -D_POSIX_C_SOURCE=200112L -D_LIBCPP_HAS_THREAD_API_PTHREAD -DPLATFORM_PS4 -DPS4 -DPOSIX -DLINUX -DGNUC -D_LINUX \
    -c "$ROOT/src/game/controller_input.cpp" -o "$out/controller_input.o"
ar rcs "$out/libplayer_controller_ps4.a" "$out/player_controller.o" "$out/controller_input.o"
echo "Player controller compiled for the PS4 target."
