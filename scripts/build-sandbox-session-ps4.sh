#!/usr/bin/env bash
set -euo pipefail
: "${OO_PS4_TOOLCHAIN:?OpenOrbis toolchain is required}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
compiler="$(command -v clang++ || true)"
[[ -n "$compiler" ]] || { echo "clang++ compiler frontend missing from PATH" >&2; exit 1; }
out="${RUNNER_TEMP:-/tmp}/sandbox-session-ps4"
mkdir -p "$out"
flags=(-fPIC --target=x86_64-pc-freebsd12-elf -U__FreeBSD__ -isysroot "$OO_PS4_TOOLCHAIN"
  -isystem "$OO_PS4_TOOLCHAIN/include" -isystem /usr/lib/llvm-14/include/c++/v1
  -include stdlib.h -include pthread.h -std=c++14 -O2 -Wall -Wextra -Werror
  -D_POSIX_C_SOURCE=200112L -D_LIBCPP_HAS_THREAD_API_PTHREAD -DPLATFORM_PS4 -DPS4 -DPOSIX -DLINUX -DGNUC -D_LINUX)
"$compiler" "${flags[@]}" -c "$ROOT/src/game/sandbox_session.cpp" -o "$out/sandbox_session.o"
"$compiler" "${flags[@]}" -c "$ROOT/src/game/addon_discovery_service.cpp" -o "$out/addon_discovery_service.o"
"$compiler" "${flags[@]}" -c "$ROOT/src/game/addon_catalog_model.cpp" -o "$out/addon_catalog_model.o"
"$compiler" "${flags[@]}" -c "$ROOT/src/game/addon_catalog_controller.cpp" -o "$out/addon_catalog_controller.o"
"$compiler" "${flags[@]}" -c "$ROOT/src/game/addon_catalog_refresh_service.cpp" -o "$out/addon_catalog_refresh_service.o"
"$compiler" "${flags[@]}" -c "$ROOT/src/game/addon_installer.cpp" -o "$out/addon_installer.o"
"$compiler" "${flags[@]}" -c "$ROOT/src/game/addon_local_package_importer.cpp" -o "$out/addon_local_package_importer.o"
"$compiler" "${flags[@]}" -c "$ROOT/src/game/addon_download_service.cpp" -o "$out/addon_download_service.o"
"$compiler" "${flags[@]}" -c "$ROOT/src/game/addon_script_load_service.cpp" -o "$out/addon_script_load_service.o"
ar rcs "$out/libsandbox_session_ps4.a" "$out/sandbox_session.o" "$out/addon_discovery_service.o" "$out/addon_catalog_model.o" "$out/addon_catalog_controller.o" "$out/addon_catalog_refresh_service.o" "$out/addon_installer.o" "$out/addon_download_service.o" "$out/addon_local_package_importer.o" "$out/addon_script_load_service.o"
echo "Sandbox session compiled for the PS4 target."
