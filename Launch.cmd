@echo off
cd /d "%~dp0"
if not exist mpds.exe (
    mingw32-make -j4
    if errorlevel 1 (
        echo Install MSYS2 UCRT64 g++ and mingw32-make or download the Windows package.
        pause
        exit /b 1
    )
)
mpds.exe --ui
if errorlevel 1 pause
