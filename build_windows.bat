@echo off
cd /d "%~dp0"
where cmake >nul 2>nul || (echo Install CMake and restart the terminal. & pause & exit /b 1)
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 goto fail
cmake --build build --config Release --target LowComp_VST3 LowCompTests --parallel 2
if errorlevel 1 goto fail
ctest --test-dir build -C Release --output-on-failure
if errorlevel 1 goto fail
echo Ready: build\LowComp_artefacts\Release\VST3\LowComp.vst3
pause
exit /b 0
:fail
echo BUILD FAILED. See messages above.
pause
exit /b 1
