#!/usr/bin/env sh
# Build + test + run Caro Pixel Edition on Linux or macOS (same steps as build_pixel.cmd on Windows).
# macOS: needs Xcode Command Line Tools (xcode-select --install) and CMake (brew install cmake).
# Linux: needs g++, cmake and libx11-dev (Debian/Ubuntu: sudo apt install build-essential cmake libx11-dev, libxft-dev optional for diacritics).
set -e
cd "$(dirname "$0")"
if ! command -v cmake >/dev/null 2>&1; then
  echo "CMake was not found. macOS: brew install cmake  |  Ubuntu: sudo apt install cmake"
  echo "Without CMake you can still run: make pixel && ./caro_pixel"
  exit 1
fi
cmake -S . -B build_pixel -DCMAKE_BUILD_TYPE=Release
cmake --build build_pixel --config Release --parallel
(cd build_pixel && ctest -C Release --output-on-failure)
if [ ! -x build_pixel/caro_pixel ]; then
  echo "GUI executable not found. Check the CMake output (Linux needs libx11-dev, libxft-dev optional for diacritics)."
  exit 1
fi
exec ./build_pixel/caro_pixel
