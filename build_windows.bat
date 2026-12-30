@echo off
setlocal
cmake -S . -B build -A x64
if errorlevel 1 exit /b 1
cmake --build build --config Release
if errorlevel 1 exit /b 1
echo.
echo Build finished. Check build\TimeGlitchFX_artefacts\Release\VST3
pause
