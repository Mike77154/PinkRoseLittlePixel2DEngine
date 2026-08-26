@echo off
cd /d "%~dp0"
if exist PinkRoseLittlePixel2DEngine.exe (
  PinkRoseLittlePixel2DEngine.exe --root game
) else if exist build\PinkRoseLittlePixel2DEngine.exe (
  build\PinkRoseLittlePixel2DEngine.exe --root game
) else (
  echo No existe PinkRoseLittlePixel2DEngine.exe. Ejecuta build_win32_mingw32.bat primero.
  pause
)
