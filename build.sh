#!/bin/bash
set -euo pipefail

root="$(cd "$(dirname "$0")" && pwd)"
build="$root/build"
output="$build/endfield-fps-plugin.dylib"

cmake -S "$root" -B "$build" -G Ninja \
  --toolchain "$root/cmake/MacCatalyst.cmake" -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" --target endfield-fps-plugin

/usr/bin/vtool -show-build "$output" | /usr/bin/grep -qw MACCATALYST
printf '%s\n' "$output"
