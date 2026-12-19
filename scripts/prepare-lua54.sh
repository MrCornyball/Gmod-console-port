#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
VERSION="5.4.9"
SHA256="2335b6c582a52654f94612bf10d2f4672805d05329aa6568b1d8cd9e5c6fb8e6"
THIRD_PARTY="$ROOT/build/third_party"
ARCHIVE="$THIRD_PARTY/lua-$VERSION.tar.gz"
SOURCE="$THIRD_PARTY/lua-$VERSION"
mkdir -p "$THIRD_PARTY"
if [[ ! -f "$ARCHIVE" ]]; then
  curl --fail --location --retry 3 "https://www.lua.org/ftp/lua-$VERSION.tar.gz" -o "$ARCHIVE"
fi
echo "$SHA256  $ARCHIVE" | sha256sum --check --status || {
  rm -f "$ARCHIVE"
  echo "Lua source checksum mismatch" >&2
  exit 1
}
if [[ ! -f "$SOURCE/src/lua.h" ]]; then
  rm -rf "$SOURCE"
  tar -xzf "$ARCHIVE" -C "$THIRD_PARTY"
fi
printf '%s\n' "$SOURCE"
