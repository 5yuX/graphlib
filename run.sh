#!/usr/bin/env bash
set -euo pipefail
root=$(cd "$(dirname "$0")" && pwd)
build=${BUILD_DIR:-"$root/build/example"}
cmake -S "$root" -B "$build" -DCMAKE_BUILD_TYPE=Release -DGRAPHLIB_BUILD_EXAMPLES=ON
cmake --build "$build" --config Release --target graphlib_basic
if [[ -x "$build/Release/graphlib_basic" ]]; then
    exec "$build/Release/graphlib_basic"
fi
exec "$build/graphlib_basic"