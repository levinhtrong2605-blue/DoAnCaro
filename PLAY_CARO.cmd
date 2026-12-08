@echo off
setlocal
cd /d "%~dp0"
if exist "build_pixel\Release\caro_pixel.exe" (
  start "Caro Pixel" "build_pixel\Release\caro_pixel.exe"
  exit /b 0
)
if exist "build_pixel\caro_pixel.exe" (
  start "Caro Pixel" "build_pixel\caro_pixel.exe"
  exit /b 0
)
call build_pixel.cmd
exit /b %errorlevel%
