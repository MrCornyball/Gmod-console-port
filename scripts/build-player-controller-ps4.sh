#!/usr/bin/env bash
set -euo pipefail
[ -n "$OO_PS4_TOOLCHAIN" ] || { echo "OO_PS4_TOOLCHAIN is required" >&2; exit 1; }
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$RUNNER_TEMP/player-controller-ps4"
mkdir -p "$OUT"
clang++ --target=x86_64-pc-freebsd12-elf -U__FreeBSD__ --sysroot="$OO_PS4_TOOLCHAIN" -std=c++14 -O2 -Wall -Wextra -Werror -DPLATFORM_PS4 -DPS4 -I"$ROOT/src" -c "$ROOT/src/game/player_controller.cpp" -o "$OUT/player_controller.o"
ar rcs "$OUT/libplayer_controller_ps4.a" "$OUT/player_controller.o"