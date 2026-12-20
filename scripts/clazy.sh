#!/bin/bash
set -euo pipefail

export CLAZY_CHECKS='level2'
DIR="build/clazy"

rm -rf "$DIR"
cmake -S . -B "$DIR" -DCMAKE_CXX_COMPILER=clazy
cmake --build  "$DIR" --parallel "$(nproc)"

