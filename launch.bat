@echo off
echo ============================================
echo   Launching Trainer Injector
echo ============================================

cd /d "%~dp0build\Release"

if not exist injector.exe (
    echo ERROR: injector.exe not found!
    echo Run rebuild.bat first.
    pause
    exit /b 1
)

if not exist trainer_overlay.dll (
    echo ERROR: trainer_overlay.dll not found!
    echo Run rebuild.bat first.
    pause
    exit /b 1
)

echo.
echo Starting injector...
start "" injector.exe

