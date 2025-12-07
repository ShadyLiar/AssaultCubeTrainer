@echo off
echo ============================================
echo   Trainer - Quick Rebuild
echo ============================================

cd /d "%~dp0build"

echo.
echo [1/2] Building trainer_overlay.dll...
"C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\MSBuild\Current\Bin\MSBuild.exe" trainer_dll.vcxproj /p:Configuration=Release /p:Platform=Win32 /v:minimal
if errorlevel 1 (
    echo ERROR: Failed to build trainer_dll
    pause
    exit /b 1
)

echo.
echo [2/2] Building injector.exe...
"C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\MSBuild\Current\Bin\MSBuild.exe" injector.vcxproj /p:Configuration=Release /p:Platform=Win32 /v:minimal
if errorlevel 1 (
    echo ERROR: Failed to build injector
    pause
    exit /b 1
)

echo.
echo ============================================
echo   Build completed successfully!
echo   Output: build\Release\
echo ============================================
echo.

