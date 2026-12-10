@echo off
title SeFruitProject Launcher (6GB VRAM Optimized)
cd /d "%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0run-sefruit.ps1" %*
if errorlevel 1 (
    echo.
    echo SeFruitProject exited with error code %errorlevel%.
    pause
)
