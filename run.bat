@echo off
rem run.bat          -> opens the game
rem run.bat checks   -> console traces and checks
cd /d "%~dp0"

set NAME=core_relay
if /i "%~1"=="checks" set NAME=relay_checks

if exist "build\Debug\%NAME%.exe" (
    "build\Debug\%NAME%.exe"
) else if exist "build\%NAME%.exe" (
    "build\%NAME%.exe"
) else (
    echo %NAME%.exe not found, run compile.bat first
    exit /b 1
)
