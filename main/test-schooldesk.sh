#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Run focused Qt tests from a configured single-config Widgets build.
set -euo pipefail
if [[ $# != 2 || ! -f "$1/CMakeCache.txt" ]]; then
    echo "Usage: bash main/test-schooldesk.sh BUILD_DIR {ranges|fixtures|dmx}" >&2
    exit 2
fi
root=$(cd "$(dirname "$0")/.." && pwd -P)
build=$(cd "$1" && pwd -P)
if ! grep -Fxq "CMAKE_HOME_DIRECTORY:INTERNAL=$root" "$build/CMakeCache.txt" ||
   grep -Eq '^(CMAKE_CONFIGURATION_TYPES:|qmlui:BOOL=(ON|TRUE|1)$)' "$build/CMakeCache.txt"; then
    echo "Expected a single-config Widgets build of $root (e.g. Ninja with -Dqmlui=OFF)." >&2
    exit 2
fi
case "$2" in
    ranges) tests=(fixtureeditor/rangebar_test) ;;
    fixtures) tests=(engine/test/{fixture,qlcchannel,qlccapability,qlcfixturedef,qlcfixturemode,qlcfixturehead,qlcphysical,qlcfixturedefcache}) ;;
    dmx) tests=(engine/test/inputoutputmap ui/test/simpledeskengine) ;;
    *) echo "Choose ranges, fixtures or dmx." >&2; exit 2 ;;
esac
targets=()
for dir in "${tests[@]}"; do
    if [[ $dir == fixtureeditor/rangebar_test ]]; then
        targets+=(rangebar_test)
    else
        targets+=("${dir##*/}_test")
    fi
done
cmake --build "$build" --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-4}" --target "${targets[@]}"
sandbox=$(mktemp -d)
trap 'rm -rf -- "$sandbox"' EXIT
export HOME="$sandbox" XDG_CONFIG_HOME="$sandbox/config" XDG_DATA_HOME="$sandbox/data"
export XDG_CACHE_HOME="$sandbox/cache" QT_QPA_PLATFORM=offscreen
for i in "${!tests[@]}"; do
    dir=${tests[i]%/rangebar_test}
    (cd "$build/$dir" && "./${targets[i]}" -silent)
done
