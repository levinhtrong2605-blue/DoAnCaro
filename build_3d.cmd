@echo off
setlocal
cd /d "%~dp0"
rem Build + test + run Caro 3D Edition (raylib/OpenGL) on Windows.
rem Needs CMake and a C++ compiler (Visual Studio 2019+ "Desktop development with C++", or MSYS2 MinGW).
rem The first build downloads raylib 5.5 source automatically (internet needed once).
where cmake >nul 2>nul
if errorlevel 1 (
  echo CMake was not found. Install or open the CMake/C++ developer environment first.
  exit /b 1
)
cmake -S . -B build_3d -DCMAKE_BUILD_TYPE=Release -DCARO_BUILD_3D=ON
if errorlevel 1 exit /b 1
cmake --build build_3d --config Release --parallel
if errorlevel 1 exit /b 1
pushd build_3d
ctest -C Release --output-on-failure
set "test_result=%errorlevel%"
popd
if not "%test_result%"=="0" exit /b %test_result%
if exist "build_3d\Release\caro_3d.exe" (
  start "Caro 3D" "build_3d\Release\caro_3d.exe"
  exit /b 0
)
if exist "build_3d\caro_3d.exe" (
  start "Caro 3D" "build_3d\caro_3d.exe"
  exit /b 0
)
echo caro_3d.exe was not built. Check the CMake output.
exit /b 1
