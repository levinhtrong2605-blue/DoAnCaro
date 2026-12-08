#!/usr/bin/env sh
# Build + test + run Caro 3D Edition (raylib/OpenGL) on Linux or macOS.
# First build downloads raylib 5.5 source automatically (needs internet once),
# unless raylib >= 5.5 is already installed (macOS: brew install raylib).
# macOS: needs Xcode Command Line Tools (xcode-select --install) and CMake (brew install cmake).
# Linux (Debian/Ubuntu): sudo apt install build-essential cmake libx11-dev libxrandr-dev \
#        libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev
set -e
cd "$(dirname "$0")"
if ! command -v cmake >/dev/null 2>&1; then
  echo "CMake was not found. macOS: brew install cmake  |  Ubuntu: sudo apt install cmake"
  exit 1
fi
cmake -S . -B build_3d -DCMAKE_BUILD_TYPE=Release -DCARO_BUILD_3D=ON
cmake --build build_3d --config Release --parallel
(cd build_3d && ctest -C Release --output-on-failure)
if [ ! -x build_3d/caro_3d ]; then
  echo "caro_3d was not built. Check the CMake output above."
  exit 1
fi
exec ./build_3d/caro_3d
