#!/usr/bin/env bash
set -euo pipefail
: "${RUNNER_TEMP:?RUNNER_TEMP is required}"
: "${OO_PS4_TOOLCHAIN:?OpenOrbis toolchain is required}"
sdk_dir="$RUNNER_TEMP/sourcesdk-minimal"
[[ -d "$sdk_dir/public/mathlib" ]] || { echo "Source SDK public math headers missing" >&2; exit 1; }
# OpenOrbis ships the PS4 linker/SDK libraries, while its sample Makefiles use
# the runner's clang/clang++ frontends with the PS4 target triple.
compiler="$(command -v clang++ || true)"
[[ -n "$compiler" ]] || { echo "clang++ compiler frontend missing from PATH" >&2; exit 1; }
probe_dir="$RUNNER_TEMP/sourcesdk-ps4-probe"
mkdir -p "$probe_dir"
cat > "$probe_dir/sdk_header_probe.cpp" <<'CPP'
#include <mathlib/vector.h>
static_assert(sizeof(Vector) == sizeof(float) * 3, "Source Vector layout changed");
extern "C" int sourcesdk_ps4_header_probe() {
    Vector origin(0.0f, 0.0f, 0.0f);
    return origin.x == 0.0f ? 0 : 1;
}
CPP
"$compiler" --target=x86_64-pc-freebsd12-elf -U__FreeBSD__ -isysroot "$OO_PS4_TOOLCHAIN" \
  -isystem "$OO_PS4_TOOLCHAIN/include" \
  -isystem /usr/lib/llvm-14/include/c++/v1 -include stdlib.h -include pthread.h -fsyntax-only -std=c++14 \
  -D_POSIX_C_SOURCE=200112L -D_LIBCPP_HAS_THREAD_API_PTHREAD -DPLATFORM_PS4 -DPOSIX -DLINUX -DGNUC -D_LINUX -D__STDC_LIMIT_MACROS \
  -I"$sdk_dir" -I"$sdk_dir/public" -I"$sdk_dir/public/mathlib" \
  -I"$sdk_dir/tier0" -I"$sdk_dir/tier1" -I"$sdk_dir/common" \
  "$probe_dir/sdk_header_probe.cpp"
echo "Source SDK Vector header passed the PS4-target compiler syntax check."
