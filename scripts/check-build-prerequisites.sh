#!/usr/bin/env bash
set -euo pipefail

fail() {
  printf 'BLOCKED: %s\n' "$1" >&2
  exit 1
}

: "${GITHUB_WORKSPACE:?GITHUB_WORKSPACE is required}"

# Keep proprietary source out of the public repository. The path should point
# to an authorized checkout mounted privately on the self-hosted runner.
[[ -n "${GMOD_PORT_SOURCE_DIR:-}" ]] || fail "Set GMOD_PORT_SOURCE_DIR to an authorized private port-source checkout."
[[ -d "$GMOD_PORT_SOURCE_DIR" ]] || fail "GMOD_PORT_SOURCE_DIR does not exist: $GMOD_PORT_SOURCE_DIR"

# OpenOrbis-based homebrew environments commonly expose OO_PS4_TOOLCHAIN.
[[ -n "${OO_PS4_TOOLCHAIN:-}" ]] || fail "Set OO_PS4_TOOLCHAIN to the installed PS4 toolchain directory."
[[ -d "$OO_PS4_TOOLCHAIN" ]] || fail "OO_PS4_TOOLCHAIN does not exist: $OO_PS4_TOOLCHAIN"

command -v cmake >/dev/null 2>&1 || fail "CMake is missing."
command -v ninja >/dev/null 2>&1 || fail "Ninja is missing."

[[ -f "$GMOD_PORT_SOURCE_DIR/CMakeLists.txt" ]] || fail "The supplied source checkout has no CMakeLists.txt; no native port build can be started."

printf 'Prerequisites look present. This check does not prove the source is PS4-compatible and does not build or package GMod.\n'
