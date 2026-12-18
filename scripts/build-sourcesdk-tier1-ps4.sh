#!/usr/bin/env bash
set -euo pipefail
: "${RUNNER_TEMP:?RUNNER_TEMP is required}"
: "${OO_PS4_TOOLCHAIN:?OpenOrbis toolchain is required}"
sdk_dir="$RUNNER_TEMP/sourcesdk-minimal"
compiler="$(command -v clang++ || true)"
archiver="$(command -v llvm-ar || command -v ar || true)"
[[ -n "$compiler" ]] || { echo "clang++ is required" >&2; exit 1; }
[[ -n "$archiver" ]] || { echo "llvm-ar or ar is required" >&2; exit 1; }
out="$RUNNER_TEMP/sourcesdk-ps4-tier1"
mkdir -p "$out/obj"
# Start with the platform-independent Tier1 utility units. Platform/filesystem,
# process, and iconv-dependent units are intentionally deferred until their
# PS4 compatibility layers exist.
sources=(
  bitbuf.cpp byteswap.cpp characterset.cpp checksum_crc.cpp checksum_md5.cpp
  checksum_sha1.cpp diff.cpp generichash.cpp rangecheckedvar.cpp
  reliabletimer.cpp snappy.cpp snappy-sinksource.cpp
  snappy-stubs-internal.cpp sparsematrix.cpp splitstring.cpp
  tokenreader.cpp uniqueid.cpp utlbinaryblock.cpp utlbuffer.cpp
  utlbufferutil.cpp utlstring.cpp utlsymbol.cpp
)
flags=(
  --target=x86_64-pc-freebsd12-elf -U__FreeBSD__ -isysroot "$OO_PS4_TOOLCHAIN"
  -isystem "$OO_PS4_TOOLCHAIN/include"
  -isystem "$OO_PS4_TOOLCHAIN/include/c++/v1"
  -isystem /usr/lib/llvm-14/include/c++/v1 -include stdlib.h -include pthread.h
  -std=c++14 -O2 -fPIC -c
  -DPS4 -DPLATFORM_PS4 -D_LIBCPP_HAS_THREAD_API_PTHREAD -DPOSIX -D_POSIX -DLINUX -D_LINUX
  -DGNUC -DCOMPILER_GCC -DNO_MALLOC_OVERRIDE -DRAD_TELEMETRY_DISABLED
  -D_POSIX_C_SOURCE=200809L -DTIER1_STATIC_LIB
  -I"$sdk_dir" -I"$sdk_dir/public" -I"$sdk_dir/public/tier0"
  -I"$sdk_dir/public/tier1" -I"$sdk_dir/public/mathlib"
  -I"$sdk_dir/tier1" -I"$sdk_dir/mathlib" -I"$sdk_dir/common"
)
for source in "${sources[@]}"; do
  echo "[PS4 tier1] $source"
  "$compiler" "${flags[@]}" "$sdk_dir/tier1/$source" -o "$out/obj/${source%.cpp}.o"
done
"$archiver" rcs "$out/libtier1_portable_ps4.a" "$out"/obj/*.o
test -s "$out/libtier1_portable_ps4.a"
echo "Built portable Source SDK Tier1 archive: $out/libtier1_portable_ps4.a"
echo "Object count: ${#sources[@]}"
