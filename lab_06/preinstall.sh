#!/usr/bin/env bash
# Встановлення залежностей для збірки та запуску (Ubuntu/Debian, Fedora, Arch, macOS).
set -euo pipefail

if command -v apt-get >/dev/null 2>&1; then
    sudo apt-get update
    sudo apt-get install -y build-essential cmake pkg-config libopencv-dev
elif command -v dnf >/dev/null 2>&1; then
    sudo dnf install -y gcc-c++ make cmake opencv-devel
elif command -v pacman >/dev/null 2>&1; then
    sudo pacman -S --needed --noconfirm base-devel cmake opencv vtk hdf5 qt6-base
elif command -v brew >/dev/null 2>&1; then
    brew install cmake opencv
else
    echo "Unsupported package manager. Install manually: C++17 compiler, CMake 3.16+, make, OpenCV 4." >&2
    exit 1
fi

echo "Dependencies installed. Next: ./build.sh"
