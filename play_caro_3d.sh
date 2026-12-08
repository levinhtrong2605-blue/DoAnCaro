#!/usr/bin/env sh
# Open Caro 3D on Linux/macOS; builds it first if needed.
# Runs from the project folder so saves/ is shared with the Console and Pixel editions.
cd "$(dirname "$0")"
if [ -x build_3d/caro_3d ]; then exec ./build_3d/caro_3d; fi
exec sh ./build_3d.sh
