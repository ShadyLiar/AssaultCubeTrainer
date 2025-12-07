@echo off
echo ============================================
echo   Trainer - Clean Rebuild
echo ============================================

cd /d "%~dp0"

echo.
echo [1/3] Cleaning build directory...
if exist build (
    rmdir /s /q build
)
mkdir build
cd build

echo.
echo [2/3] Generating project files...
cmake .. -G "Visual Studio 17 2022" -A Win32
if errorlevel 1 (
    echo ERROR: CMake configuration failed
    pause
    exit /b 1
)

echo.
echo [3/3] Building all projects...
"C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\MSBuild\Current\Bin\MSBuild.exe" trainer.sln /p:Configuration=Release /p:Platform=Win32 /v:minimal
if errorlevel 1 (
    echo ERROR: Build failed
    pause
    exit /b 1
)

echo.
echo ============================================
echo   Clean rebuild completed successfully!
echo   Output: build\Release\
echo ============================================
echo.
