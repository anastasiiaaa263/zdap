#!/usr/bin/env bash
# Встановлення залежностей та завантаження нейромережі для детекції облич.
set -euo pipefail
cd "$(dirname "$0")"

if command -v apt-get >/dev/null 2>&1; then
    sudo apt-get update
    sudo apt-get install -y build-essential cmake pkg-config wget libopencv-dev
elif command -v dnf >/dev/null 2>&1; then
    sudo dnf install -y gcc-c++ make cmake wget opencv-devel
elif command -v pacman >/dev/null 2>&1; then
    sudo pacman -S --needed --noconfirm base-devel cmake wget opencv vtk hdf5 qt6-base
elif command -v brew >/dev/null 2>&1; then
    brew install cmake wget opencv
else
    echo "Unsupported package manager. Install manually: C++17 compiler, CMake 3.16+, make, wget, OpenCV 4." >&2
    exit 1
fi

# Нейромережа ResNet-10 SSD для детекції облич (приклади OpenCV).
mkdir -p models
if [ ! -s models/deploy.prototxt ]; then
    wget -O models/deploy.prototxt \
        https://raw.githubusercontent.com/opencv/opencv/master/samples/dnn/face_detector/deploy.prototxt
fi
if [ ! -s models/res10_300x300_ssd_iter_140000.caffemodel ]; then
    wget -O models/res10_300x300_ssd_iter_140000.caffemodel \
        https://raw.githubusercontent.com/opencv/opencv_3rdparty/dnn_samples_face_detector_20170830/res10_300x300_ssd_iter_140000.caffemodel
fi

echo "Dependencies and model are ready. Next: ./build.sh"
