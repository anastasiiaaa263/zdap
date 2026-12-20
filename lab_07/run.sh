#!/usr/bin/env bash
# Запуск програми. Усі аргументи передаються програмі, наприклад:
#   ./run.sh                     # камера 0
#   ./run.sh --camera 1          # інша камера
#   ./run.sh --video demo.mp4    # відеофайл замість камери
set -euo pipefail
cd "$(dirname "$0")"

if [ ! -x build/lab7 ]; then
    echo "Binary not found, building first..."
    ./build.sh
fi

exec ./build/lab7 "$@"
