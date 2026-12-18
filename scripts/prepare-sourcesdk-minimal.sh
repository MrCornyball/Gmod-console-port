#!/usr/bin/env bash
set -euo pipefail

# Pin the GMod-compatible Source SDK headers/sources used by this port.
# This is an SDK dependency, not a complete runnable Source engine.
readonly SDK_REPO="https://github.com/danielga/sourcesdk-minimal.git"
readonly SDK_COMMIT="ab7be3ebe52c608bbf7b846f757fe18886b9f305"
: "${RUNNER_TEMP:?RUNNER_TEMP is required}"
sdk_dir="${RUNNER_TEMP}/sourcesdk-minimal"

if [[ -d "$sdk_dir/.git" ]]; then
  git -C "$sdk_dir" fetch --depth 1 origin "$SDK_COMMIT"
  git -C "$sdk_dir" checkout --detach "$SDK_COMMIT"
else
  git clone --filter=blob:none --no-checkout "$SDK_REPO" "$sdk_dir"
  git -C "$sdk_dir" fetch --depth 1 origin "$SDK_COMMIT"
  git -C "$sdk_dir" checkout --detach "$SDK_COMMIT"
fi

for required in premake5.lua engine tier0 tier1 tier2 tier3 common mathlib public game; do
  [[ -e "$sdk_dir/$required" ]] || {
    echo "Missing required Source SDK component: $required" >&2
    exit 1
  }
done

cpp_count="$(find "$sdk_dir" -type f -name '*.cpp' | wc -l)"
header_count="$(find "$sdk_dir" -type f \( -name '*.h' -o -name '*.hpp' \) | wc -l)"
python3 "$(dirname "$0")/patch-sourcesdk-ps4.py"
printf 'Prepared sourcesdk-minimal %s\n' "$SDK_COMMIT"
printf 'SDK inventory: %s C++ source files, %s headers\n' "$cpp_count" "$header_count"
printf '%s\n' "$SDK_COMMIT" > "$RUNNER_TEMP/sourcesdk-minimal.commit"
