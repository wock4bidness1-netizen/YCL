@echo off
REM ============================================================================
REM YCL VST3 Plugin Build Script for Windows
REM ============================================================================
REM Requirements:
REM - Visual Studio 2022 (with C++ workload)
REM - CMake 3.20+
REM - VST3 SDK (set VST3_SDK_PATH env var or place at ../vst3sdk)
REM - Git (for VSTGUI submodule)
REM ============================================================================

setlocal enabledelayedexpansion

echo.
echo ============================================================
echo  YCL Vocal Auto-Mix Plugin - Build Script
echo ============================================================
echo.

REM ---- Check for CMake ----
cmake --version >nul 2>&1
if errorlevel 1 (
    echo [ERROR] CMake not found in PATH.
    echo         Install from https://cmake.org/download/
    exit /b 1
)

REM ---- Check for VST3 SDK ----
if "%VST3_SDK_PATH%"=="" (
    if not exist "..\vst3sdk\pluginterfaces\vst\ivstplugindistribution.h" (
        echo [ERROR] VST3 SDK not found.
        echo         Set VST3_SDK_PATH environment variable or place SDK at ../vst3sdk
        echo         Download from: https://github.com/steinbergmedia/vst3sdk
        exit /b 1
    )
    set VST3_SDK_PATH=..\vst3sdk
)
echo [INFO] VST3 SDK: %VST3_SDK_PATH%

REM ---- Initialize VSTGUI submodule ----
if not exist "vstgui\CMakeLists.txt" (
    echo [INFO] Initializing VSTGUI submodule...
    git submodule update --init --recursive
    if errorlevel 1 (
        echo [ERROR] Failed to initialize VSTGUI submodule.
        echo         Run manually: git submodule update --init --recursive
        exit /b 1
    )
)

REM ---- Configure ----
echo.
echo [INFO] Configuring with CMake...
mkdir build 2>nul
cd build

cmake .. ^
    -G "Visual Studio 17 2022" ^
    -A x64 ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DVST3_SDK_PATH="%VST3_SDK_PATH%"

if errorlevel 1 (
    echo [ERROR] CMake configuration failed.
    exit /b 1
)

REM ---- Build ----
echo.
echo [INFO] Building YCL.vst3...
cmake --build . --config Release --parallel

if errorlevel 1 (
    echo [ERROR] Build failed.
    exit /b 1
)

REM ---- Verify output ----
if exist "Release\YCL.vst3\Contents\x86_64-win\YCL.vst3" (
    echo.
    echo ============================================================
    echo [SUCCESS] Build complete!
    echo Output: %CD%\Release\YCL.vst3
    echo ============================================================
    echo.
    echo To install in FL Studio:
    echo   1. Copy the .vst3 folder to:
    echo      %LOCALAPPDATA%\Programs\Common\VST3\
    echo   2. Or use: cmake --build . --target copy_to_flstudio
    echo   3. Rescan plugins in FL Studio
) else (
    echo [ERROR] Plugin not found at expected location.
    exit /b 1
)

cd ..