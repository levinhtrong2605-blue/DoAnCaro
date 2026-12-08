@echo off
setlocal
cd /d "%~dp0"
where cmake >nul 2>nul
if errorlevel 1 (
  echo CMake was not found. Install or open the CMake/C++ developer environment first.
  exit /b 1
)
cmake -S . -B build_pixel -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 exit /b 1
cmake --build build_pixel --config Release
if errorlevel 1 exit /b 1
pushd build_pixel
if errorlevel 1 exit /b 1
ctest -C Release --output-on-failure
set "test_result=%errorlevel%"
popd
if not "%test_result%"=="0" exit /b %test_result%
if exist "build_pixel\Release\caro_pixel.exe" (
  start "Caro Pixel" "build_pixel\Release\caro_pixel.exe"
  exit /b 0
)
if exist "build_pixel\caro_pixel.exe" (
  start "Caro Pixel" "build_pixel\caro_pixel.exe"
  exit /b 0
)
echo GUI executable not found. Check CMake output.
exit /b 1
