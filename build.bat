@echo off
setlocal
cd /d "%~dp0"
if not exist "%~dp0tcc\tcc.exe" powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0get-tcc.ps1" || (echo [X] Could not get the C compiler. & exit /b 1)
"%~dp0tcc\tcc.exe" -m64 -Wall -Wl,-subsystem=windows -o "%~dp0Klyntiq.exe" "%~dp0src\main.c" -lkernel32 -luser32 -lgdi32
if errorlevel 1 (echo [X] Build failed. If Klyntiq is open, close it first. & exit /b 1)
echo [OK] Built Klyntiq.exe
