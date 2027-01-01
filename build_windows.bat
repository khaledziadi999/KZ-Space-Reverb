@echo off
setlocal
echo ======================================================
echo   KZ Space Reverb - Windows VST3 / Standalone Builder
echo ======================================================
echo.

where cmake >nul 2>nul
if errorlevel 1 (
    echo [ERROR] CMake was not found in PATH.
    echo Please install CMake from https://cmake.org/download/ and Visual Studio Build Tools C++.
    pause
    exit /b 1
)

echo [1/2] Configuring CMake and fetching JUCE 7.0.12...
cmake -B build -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 (
    echo [ERROR] CMake configuration failed. Make sure Visual Studio C++ Desktop workload is installed.
    pause
    exit /b 1
)

echo.
echo [2/2] Building KZ Space Reverb (VST3 + Standalone)...
cmake --build build --config Release --target KZSpaceReverb_VST3 KZSpaceReverb_Standalone --parallel
if errorlevel 1 (
    echo [ERROR] Build failed.
    pause
    exit /b 1
)

echo.
echo ======================================================
echo   BUILD SUCCEEDED!
echo ======================================================
echo VST3 Plugin location:
echo   %CD%\build\KZSpaceReverb_artefacts\Release\VST3\KZ Space Reverb.vst3
echo.
echo Copy "KZ Space Reverb.vst3" into:
echo   C:\Program Files\Common Files\VST3\
echo Then rescan plugins in FL Studio (Options ^> Manage Plugins ^> Find installed plugins).
echo.
pause
