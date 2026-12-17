set -euo pipefail

for type in Debug Release
do
    rm -rf "build/"
    cmake -S . -B "build/" -DCMAKE_BUILD_TYPE="$type"
    cmake --build  "build/" --parallel "$(nproc)"
done
