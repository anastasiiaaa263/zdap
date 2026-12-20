#!/usr/bin/env bash
# Збірка проєкту за допомогою CMake + make.
set -euo pipefail
cd "$(dirname "$0")"

mkdir -p build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j"$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 2)"

echo "Build finished: build/lab7. Next: ./run.sh"
