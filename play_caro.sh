#!/usr/bin/env sh
# Open Caro Pixel Edition on Linux/macOS; builds it first if needed.
# Runs from the project folder so saves/ and pixel_settings.dat stay in one place.
cd "$(dirname "$0")"
if [ -x build_pixel/caro_pixel ]; then exec ./build_pixel/caro_pixel; fi
exec sh ./build_pixel.sh
