#!/usr/bin/env bash
set -euo pipefail
: "${RUNNER_TEMP:?RUNNER_TEMP is required}"
: "${OO_PS4_TOOLCHAIN:?OpenOrbis toolchain is required}"
sdk_dir="$RUNNER_TEMP/sourcesdk-minimal"
compiler="$(command -v clang++ || true)"
archiver="$(command -v llvm-ar || command -v ar || true)"
[[ -n "$compiler" ]] || { echo "clang++ is required" >&2; exit 1; }
[[ -n "$archiver" ]] || { echo "llvm-ar or ar is required" >&2; exit 1; }
[[ -f "$OO_PS4_TOOLCHAIN/include/math.h" ]] || { echo "OpenOrbis PS4 sysroot math.h missing" >&2; exit 1; }
out="$RUNNER_TEMP/sourcesdk-ps4-mathlib"
mkdir -p "$out/obj"
sources=(
  IceKey.cpp almostequal.cpp anorms.cpp bumpvects.cpp color_conversion.cpp
  halton.cpp imagequant.cpp lightdesc.cpp mathlib_base.cpp polyhedron.cpp
  powsse.cpp quantize.cpp randsse.cpp simdvectormatrix.cpp
  sparse_convolution_noise.cpp spherical.cpp sse.cpp sseconst.cpp
  ssenoise.cpp vector.cpp vmatrix.cpp
)
flags=(
  --target=x86_64-pc-freebsd12-elf -U__FreeBSD__ -isysroot "$OO_PS4_TOOLCHAIN"
  -isystem "$OO_PS4_TOOLCHAIN/include"
  -isystem "$OO_PS4_TOOLCHAIN/include/c++/v1"
  -isystem /usr/lib/llvm-14/include/c++/v1 -include stdlib.h -include pthread.h
  -std=c++14 -O2 -fPIC -c
  -DPS4 -DPLATFORM_PS4 -D_LIBCPP_HAS_THREAD_API_PTHREAD -DPOSIX -D_POSIX -DLINUX -D_LINUX -DGNUC -DCOMPILER_GCC
  -DNO_MALLOC_OVERRIDE -DRAD_TELEMETRY_DISABLED -DMATHLIB_LIB
  -I"$sdk_dir" -I"$sdk_dir/public" -I"$sdk_dir/public/mathlib"
  -I"$sdk_dir/public/tier0" -I"$sdk_dir/public/tier1"
  -I"$sdk_dir/mathlib" -I"$sdk_dir/common" -I"$sdk_dir/engine"
)
for source in "${sources[@]}"; do
  echo "[PS4 mathlib] $source"
  "$compiler" "${flags[@]}" "$sdk_dir/mathlib/$source" -o "$out/obj/${source%.cpp}.o"
done
"$archiver" rcs "$out/libmathlib_ps4.a" "$out"/obj/*.o
test -s "$out/libmathlib_ps4.a"
echo "Built Source SDK mathlib archive: $out/libmathlib_ps4.a"
echo "Object count: ${#sources[@]}"
