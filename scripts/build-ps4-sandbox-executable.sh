#!/usr/bin/env bash
set -euo pipefail
: "${OO_PS4_TOOLCHAIN:?OpenOrbis toolchain is required}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
RUNNER_TEMP="${RUNNER_TEMP:-/tmp}"
clangxx="$(command -v clang++ || true)"
ld="$(command -v ld.lld || true)"
[[ -n "$clangxx" && -n "$ld" ]] || { echo "clang++ and ld.lld are required" >&2; exit 1; }

out="$RUNNER_TEMP/ps4-sandbox-executable"
mkdir -p "$out"
flags=(-fPIC --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables
  -U__FreeBSD__ -isysroot "$OO_PS4_TOOLCHAIN"
  -isystem "$OO_PS4_TOOLCHAIN/include"
  -isystem "$OO_PS4_TOOLCHAIN/include/c++/v1"
  -include stdlib.h -include pthread.h
  -std=c++14 -O2 -fexceptions -fcxx-exceptions -Wall -Wextra -Werror
  -D_POSIX_C_SOURCE=200112L -D_LIBCPP_HAS_THREAD_API_PTHREAD
  -DPLATFORM_PS4 -DPS4 -DPOSIX -DLINUX -DGNUC -D_LINUX)
"$clangxx" "${flags[@]}" -c "$ROOT/src/platform/ps4/main.cpp" -o "$out/main.o"
custom_shader_objects=()
if [[ -n "${PS4_SHADER_TABLE_CPP:-}" ]]; then
  [[ -s "$PS4_SHADER_TABLE_CPP" ]] || { echo "Custom shader table not found: $PS4_SHADER_TABLE_CPP" >&2; exit 1; }
  "$clangxx" "${flags[@]}" -c "$PS4_SHADER_TABLE_CPP" -o "$out/ps4_custom_shader_table.o"
  custom_shader_objects+=("$out/ps4_custom_shader_table.o")
else
  echo "WARNING: no custom shader table supplied; the generated EBOOT cannot find the world_solid shader entries." >&2
fi

archives=(
  "$RUNNER_TEMP/ps4-bsp-map-loader/libps4_bsp_map_loader.a"
  "$RUNNER_TEMP/studio-model-loader-ps4/libstudio_model_loader_ps4.a"
  "$RUNNER_TEMP/player-controller-ps4/libplayer_controller_ps4.a"
  "$RUNNER_TEMP/sandbox-registry-ps4/libsandbox_registry_ps4.a"
  "$RUNNER_TEMP/addon-registration-api-ps4/libaddon_registration_api_ps4.a"
  "$RUNNER_TEMP/ps4-addon-script-load-service/libaddon_script_load_service_ps4.a"
  "$RUNNER_TEMP/ps4-addon-script-source/libps4_addon_script_source.a"
  "$RUNNER_TEMP/lua54-runtime-ps4/liblua54_sandbox.a"
  "$RUNNER_TEMP/spawn-menu-model-ps4/libspawn_menu_model_ps4.a"
  "$RUNNER_TEMP/addon-manifest-ps4/libaddon_manifest_ps4.a"
  "$RUNNER_TEMP/spawn-service-ps4/libspawn_service_ps4.a"
  "$RUNNER_TEMP/addon-installer-ps4/libaddon_installer_ps4.a"
  "$RUNNER_TEMP/addon-package-archive-ps4/libaddon_package_archive_ps4.a"
  "$RUNNER_TEMP/addon-archive-package-source-ps4/libaddon_archive_package_source_ps4.a"
  "$RUNNER_TEMP/addon-local-package-importer-ps4/libaddon_local_package_importer_ps4.a"
  "$RUNNER_TEMP/ps4-installed-addon-source/libps4_installed_addon_source.a"
  "$RUNNER_TEMP/ps4-addon-state-store/libps4_addon_state_store.a"
  "$RUNNER_TEMP/ps4-addon-sha256/libps4_addon_sha256.a"
  "$RUNNER_TEMP/ps4-addon-storage/libps4_addon_storage.a"
  "$RUNNER_TEMP/ps4-local-addon-archive-transport/libps4_local_addon_archive_transport.a"
  "$RUNNER_TEMP/sandbox-world-ps4/libsandbox_world_ps4.a"
  "$RUNNER_TEMP/physics-gun-ps4/libphysics_gun_ps4.a"
  "$RUNNER_TEMP/spawn-menu-controller-ps4/libspawn_menu_controller_ps4.a"
  "$RUNNER_TEMP/physics-gun-controller-ps4/libphysics_gun_controller_ps4.a"
  "$RUNNER_TEMP/sandbox-game-loop-ps4/libsandbox_game_loop_ps4.a"
  "$RUNNER_TEMP/sandbox-camera-controller-ps4/libsandbox_camera_controller_ps4.a"
  "$RUNNER_TEMP/sandbox-input-adapter-ps4/libsandbox_input_adapter_ps4.a"
  "$RUNNER_TEMP/ps4-pad-input/libps4_pad_input.a"
  "$RUNNER_TEMP/sandbox-runtime-ps4/libsandbox_runtime_ps4.a"
  "$RUNNER_TEMP/sandbox-session-ps4/libsandbox_session_ps4.a"
  "$RUNNER_TEMP/sandbox-application-ps4/libsandbox_application_ps4.a"
  "$RUNNER_TEMP/ps4-sandbox-bootstrap/libps4_sandbox_bootstrap.a"
  "$RUNNER_TEMP/ps4-piglet-context/libps4_piglet_context.a"
  "$RUNNER_TEMP/ps4-precompiled-shaders/libps4_precompiled_shaders.a"
  "$RUNNER_TEMP/ps4-bsp-gpu-mesh/libps4_bsp_gpu_mesh.a"
  "$RUNNER_TEMP/ps4-world-renderer/libps4_world_renderer.a"
  "$RUNNER_TEMP/ps4-sandbox-graphics/libps4_sandbox_graphics.a"
  "$RUNNER_TEMP/ps4-sandbox-game/libps4_sandbox_game.a"
)
for archive in "${archives[@]}"; do
  [[ -s "$archive" ]] || { echo "Missing required archive: $archive" >&2; exit 1; }
done
[[ -s "$RUNNER_TEMP/ps4-bsp-reader/bsp_reader.o" ]] || {
  echo "Missing BSP reader object" >&2; exit 1;
}

"$ld" -m elf_x86_64 --script "$OO_PS4_TOOLCHAIN/link.x" --eh-frame-hdr -pie \
  -L"$OO_PS4_TOOLCHAIN/lib" \
  "$out/main.o" "$RUNNER_TEMP/ps4-bsp-reader/bsp_reader.o" \
  --start-group "${archives[@]}" --end-group \
  -lc -lkernel -lc++ -lSceShellCoreUtil -lSceSysmodule \
  -lSceSystemService -lScePigletv2VSH -lScePrecompiledShaders -lm \
  -lSceRtc -lScePad -lSceUserService "$OO_PS4_TOOLCHAIN/lib/crt1.o" \
  -o "$out/sandbox.elf"

if [[ -n "${PS4_SHADER_TABLE_CPP:-}" ]]; then
  create_fself="$OO_PS4_TOOLCHAIN/bin/linux/create-fself"
  [[ -x "$create_fself" ]] || { echo "Missing OpenOrbis create-fself: $create_fself" >&2; exit 1; }
  "$create_fself" -in="$out/sandbox.elf" -out="$out/eboot.bin" \
    --eboot "eboot.bin" --paid 0x3800000000000035 \
    --authinfo "000000000000000000000000001C004000FF000000000080000000000000000000000000000000000000008000400040000000000000008000000000000000080040FFFF000000F000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000"
  test -s "$out/eboot.bin"
  echo "Linked PS4 sandbox ELF and generated EBOOT.BIN in $out"
else
  echo "Linked PS4 sandbox ELF in $out (link-only: no custom shader table, so no EBOOT was emitted)."
fi
