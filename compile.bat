@echo off
rem builds core_relay and relay_checks
rem optional: compile.bat C:/path/to/raylib-5.5  (local raylib source folder)
cd /d "%~dp0"

set RL=
if not "%~1"=="" set RL=-DRELAY_RAYLIB_SOURCE_DIR="%~1"

rem msys2 compilers are often not in PATH, add them
set FOUND=
where g++ >nul 2>&1 && set FOUND=1
call :addpath "C:\msys64\ucrt64\bin"
call :addpath "C:\msys64\mingw64\bin"
call :addpath "C:\msys64\clang64\bin"
call :addpath "D:\msys64\ucrt64\bin"
call :addpath "D:\msys64\mingw64\bin"

rem reuse an old good configure
if exist build\CMakeCache.txt (
    cmake -S . -B build %RL% >nul 2>&1
    if not errorlevel 1 goto build
)

if exist cmake_log.txt del cmake_log.txt

rem find a generator that works on this pc
call :try "Visual Studio 17 2022" "-A x64"
if not errorlevel 1 goto build
call :try "Visual Studio 16 2019" "-A x64"
if not errorlevel 1 goto build
call :try "MinGW Makefiles" ""
if not errorlevel 1 goto build
call :try "Ninja" ""
if not errorlevel 1 goto build
call :try "NMake Makefiles" ""
if not errorlevel 1 goto build

echo.
echo configure failed on every generator. last errors:
type cmake_log.txt
echo.
echo if you use msys2 open its mingw64 shell and run:
echo   pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-make
echo or install Visual Studio Build Tools with "Desktop development with C++"
exit /b 1

:addpath
if defined FOUND exit /b 0
if exist "%~1\g++.exe" set "PATH=%~1;%PATH%" & set FOUND=1 & echo using compiler in %~1
exit /b 0

:try
echo trying %~1 ...
if exist build rmdir /s /q build
echo ---- %~1 >> cmake_log.txt
cmake -S . -B build -G %1 %~2 -DCMAKE_BUILD_TYPE=Debug %RL% >> cmake_log.txt 2>&1
exit /b %errorlevel%

:build
cmake --build build --config Debug
if errorlevel 1 (
    echo.
    echo build failed
    exit /b 1
)
echo.
echo build ok, now run run.bat
exit /b 0
