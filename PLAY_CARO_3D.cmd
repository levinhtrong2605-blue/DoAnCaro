@echo off
setlocal
cd /d "%~dp0"
if exist "build_3d\Release\caro_3d.exe" (
  start "Caro 3D" "build_3d\Release\caro_3d.exe"
  exit /b 0
)
if exist "build_3d\caro_3d.exe" (
  start "Caro 3D" "build_3d\caro_3d.exe"
  exit /b 0
)
call build_3d.cmd
exit /b %errorlevel%
