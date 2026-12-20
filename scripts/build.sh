#!/bin/bash
set -euo pipefail

for compiler in gcc clang
do
    case "$compiler" in
        gcc) export CC="gcc"; export CXX="g++" ;;
        clang) export CC="clang"; export CXX="clang++" ;;
    esac
    for type in Debug Release
    do
        echo "Building ${type} ${compiler}"
        DIR="build/$type"
        rm -rf "$DIR"
        cmake -S . -B "$DIR" -DCMAKE_BUILD_TYPE="$type"
        cmake --build  "$DIR" --parallel "$(nproc)"
    done
done
