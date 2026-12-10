@echo off
title SeFruitProject — Official Runtime Downloader
cd /d "%~dp0"
echo Downloading & verifying official D3D12, DLSS, FSR, SDL3, and DLSS INT8 runtimes...
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\get-runtimes.ps1" -Destination "%~dp0." -Components D3D12,DLSS,FSR,SDL3,DLSSINT8
echo.
if errorlevel 1 (
    echo Runtime download failed. Check your internet connection and retry.
) else (
    echo Runtimes installed successfully! You can now run Play-SeFruitProject.cmd.
)
pause
