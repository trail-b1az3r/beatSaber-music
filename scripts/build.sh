#!/usr/bin/env bash
# Builds a .qmod into dist/. Usage: scripts/build.sh 1.40.8|1.45.3|1.47.0
# Needs cmake, ninja and ANDROID_NDK_HOME, plus:
#   1.40.8: qpm (version 1) and NDK r27c
#   1.45.3: qpm (version 1) and NDK r29
#   1.47.0: qpm2 and NDK r30
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
target=${1:-}
if [[ -z $target || ! -d $root/targets/$target ]]; then
    echo "Usage: scripts/build.sh 1.40.8|1.45.3|1.47.0" >&2
    exit 1
fi
: "${ANDROID_NDK_HOME:?Set ANDROID_NDK_HOME to the Android NDK folder}"

cd "$root/targets/$target"
echo "$ANDROID_NDK_HOME" > ndkpath.txt
qpm=qpm
skip_build=()
if [[ -f qpm2.json ]]; then
    qpm=qpm2
    skip_build=(--skip_build)
fi

$qpm restore
cmake -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -B build -S .
cmake --build build
$qpm qmod zip "${skip_build[@]}"

mkdir -p "$root/dist"
mv BeatSaberMusic.qmod "$root/dist/BeatSaberMusic-$target.qmod"
echo "Built dist/BeatSaberMusic-$target.qmod"
