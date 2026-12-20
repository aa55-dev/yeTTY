#!/bin/bash
set -euo pipefail

for type in Debug Release
do
    DIR="build/$type"
    rm -rf "$DIR"
    cmake -S . -B "$DIR" -DCMAKE_BUILD_TYPE="$type"
    cmake --build  "$DIR" --parallel "$(nproc)"
done
