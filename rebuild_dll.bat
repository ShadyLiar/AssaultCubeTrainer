@echo off
echo ============================================
echo   Trainer - Rebuild DLL Only
echo ============================================

cd /d "%~dp0build"

echo.
echo Building trainer_overlay.dll...
"C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\MSBuild\Current\Bin\MSBuild.exe" trainer_dll.vcxproj /p:Configuration=Release /p:Platform=Win32 /v:minimal
if errorlevel 1 (
    echo ERROR: Failed to build trainer_dll
    pause
    exit /b 1
)

echo.
echo ============================================
echo   DLL rebuilt successfully!
echo   Output: build\Release\trainer_overlay.dll
echo ============================================
echo.

