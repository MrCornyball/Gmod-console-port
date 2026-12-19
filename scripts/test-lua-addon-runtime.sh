#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
bash "$ROOT/scripts/prepare-lua54.sh" >/dev/null
SOURCE="$ROOT/build/third_party/lua-5.4.9/src"
OUT="${TMPDIR:-/tmp}/lua-addon-script-runtime-test"
mkdir -p "$OUT"
cc="${CC:-cc}"
cxx="${CXX:-c++}"
sources=(lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes
  lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib ltablib
  lstrlib lmathlib lutf8lib)
objects=()
for name in "${sources[@]}"; do
  object="$OUT/$name.o"
  "$cc" -std=c99 -O2 -Wall -Wextra -I"$SOURCE" -c "$SOURCE/$name.c" -o "$object"
  objects+=("$object")
done
"$cxx" -std=c++14 -O2 -Wall -Wextra -Werror -I"$SOURCE" -I"$ROOT/src" \
  "$ROOT/src/game/sandbox_registry.cpp" \
  "$ROOT/src/game/addon_registration_api.cpp" \
  "$ROOT/src/game/lua_addon_script_runtime.cpp" \
  "$ROOT/tests/lua_addon_script_runtime_test.cpp" \
  "${objects[@]}" -lm -o "$OUT/test"
"$OUT/test"

"$cxx" -std=c++14 -O2 -Wall -Wextra -Werror -I"$SOURCE" -I"$ROOT/src" \
  "$ROOT/src/game/sandbox_registry.cpp" \
  "$ROOT/src/game/addon_registration_api.cpp" \
  "$ROOT/src/game/addon_catalog_model.cpp" \
  "$ROOT/src/game/addon_manifest.cpp" \
  "$ROOT/src/game/addon_script_load_service.cpp" \
  "$ROOT/src/game/lua_addon_script_runtime.cpp" \
  "$ROOT/src/game/spawn_service.cpp" \
  "$ROOT/tests/lua_addon_registration_integration_test.cpp" \
  "${objects[@]}" -lm -o "$OUT/integration"
"$OUT/integration"
echo "Restricted Lua runtime and Lua-to-prop-spawn integration tests passed."
