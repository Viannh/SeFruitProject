@echo off
REM Build SeFruitProject.exe from src-engine (default: portable x86-64-v3; pass "native" to optimize for your exact CPU)
setlocal
set "TARGET_CPU=x86-64-v3"
if /I "%~1"=="native" set "TARGET_CPU=native"

if exist "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" (
    call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
) else if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" (
    call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
)

set "RUSTFLAGS=-C target-cpu=%TARGET_CPU%"
cd /d "%~dp0..\src-engine"
echo Building SeFruitProject.exe (target-cpu=%TARGET_CPU%, Fat LTO)...
cargo build --release --locked -p larp --target x86_64-pc-windows-msvc
if errorlevel 1 exit /b %errorlevel%
copy /Y "target\x86_64-pc-windows-msvc\release\SeFruitProject.exe" "%~dp0..\SeFruitProject.exe"
echo Done! Updated SeFruitProject.exe.
