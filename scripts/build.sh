#!/usr/bin/env bash
# Builds a .qmod into dist/. Usage: scripts/build.sh 1.40.8|1.45.3
# Needs qpm, cmake and ninja, and ANDROID_NDK_HOME set to NDK r27c for 1.40.8 or r29 for 1.45.3.
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
target=${1:-}
if [[ -z $target || ! -d $root/targets/$target ]]; then
    echo "Usage: scripts/build.sh 1.40.8|1.45.3" >&2
    exit 1
fi
: "${ANDROID_NDK_HOME:?Set ANDROID_NDK_HOME to the Android NDK folder}"

cd "$root/targets/$target"
echo "$ANDROID_NDK_HOME" > ndkpath.txt
qpm restore
cmake -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -B build -S .
cmake --build build
qpm qmod zip

mkdir -p "$root/dist"
mv BeatSaberMusic.qmod "$root/dist/BeatSaberMusic-$target.qmod"
echo "Built dist/BeatSaberMusic-$target.qmod"
