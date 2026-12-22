@echo off
rem Builds Klyntiq.exe. install.bat calls this with "nopause".
setlocal
title Klyntiq - build
cd /d "%~dp0"
set "RESULT=1"

if not exist "src\main.c" (
    echo [X] The src folder is missing. If this is a zip file, extract all of it first.
    goto end
)

rem Ask Klyntiq to close. It keeps unsaved text by itself. Wait up to 15 seconds.
set /a TRIES=0
:close
tasklist /fi "imagename eq Klyntiq.exe" 2>nul | "%SystemRoot%\System32\find.exe" /i "Klyntiq.exe" >nul || goto closed
if %TRIES% equ 0 echo Closing Klyntiq...
if %TRIES% geq 15 goto stillopen
taskkill /im Klyntiq.exe >nul 2>&1
set /a TRIES+=1
ping -n 2 127.0.0.1 >nul
goto close

:stillopen
echo [X] Klyntiq is still open. Close it and try again.
goto end

:closed
if exist "tcc\tcc.exe" goto compile
powershell -NoProfile -ExecutionPolicy Bypass -File "get-tcc.ps1"
if not exist "tcc\tcc.exe" (
    echo [X] Could not get the C compiler. Check your internet connection and try again.
    goto end
)

:compile
"tcc\tcc.exe" -m64 -Wall -Wl,-subsystem=windows -o "Klyntiq.exe" "src\main.c" -lkernel32 -luser32 -lgdi32
if errorlevel 1 (
    echo [X] Build failed. The reason is shown above.
    goto end
)
echo [OK] Built Klyntiq.exe
set "RESULT=0"

:end
if /i not "%~1"=="nopause" pause
exit /b %RESULT%
