#!/bin/sh
set -eu
root=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
if [ ! -f "$root/build/CMakeCache.txt" ] || [ ! -x "$root/build/bin/saltspine" ]; then
  cmake -S "$root" -B "$root/build" -DCMAKE_BUILD_TYPE=Release -DSALTSPINE_BUILD_GAME=ON
fi
cmake --build "$root/build" --config Release --parallel --target saltspine
exec "$root/build/bin/saltspine" "$@"
