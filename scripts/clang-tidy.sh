#!/bin/bash
set -euo pipefail

DIR="build/clang-tidy/"

rm -rf "$DIR"
cmake -S . -B "$DIR" -DCMAKE_BUILD_TYPE=Debug -DENABLE_CLANG_TIDY=ON
cmake --build  "$DIR" --parallel "$(nproc)"
