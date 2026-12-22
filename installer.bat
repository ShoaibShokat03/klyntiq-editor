@echo off
rem Makes KlyntiqSetup.exe: one file that installs Klyntiq on any 64-bit Windows 10 or 11 PC.
setlocal
title Klyntiq - make the setup
cd /d "%~dp0"
set "RESULT=1"
set "OUT=setup\build"
echo.
echo  Making KlyntiqSetup.exe
echo  -----------------------
echo.

if not exist "src\main.c" goto missing
if not exist "setup\setup.c" goto missing
if exist "tcc\tcc.exe" goto compile
powershell -NoProfile -ExecutionPolicy Bypass -File "get-tcc.ps1"
if not exist "tcc\tcc.exe" (
    echo [X] Could not get the C compiler. Check your internet connection and try again.
    goto end
)

:compile
if not exist "%OUT%" mkdir "%OUT%"
del /q "%OUT%\*.exe" 2>nul

"tcc\tcc.exe" -m64 -Wall -Wl,-subsystem=windows -o "%OUT%\Klyntiq.exe" "src\main.c" -lkernel32 -luser32 -lgdi32 || goto failed
"tcc\tcc.exe" -run "setup\pack.c" "%OUT%\Klyntiq.exe" klyntiq.ico Klyntiq.exe.manifest || goto failed
echo [OK] Klyntiq is built

"tcc\tcc.exe" -m64 -Wall -Wl,-subsystem=windows -o "%OUT%\Uninstall.exe" "setup\setup.c" -lkernel32 -luser32 -lgdi32 || goto failed
copy /y "%OUT%\Uninstall.exe" "%OUT%\Setup.exe" >nul || goto failed
"tcc\tcc.exe" -run "setup\pack.c" "%OUT%\Uninstall.exe" klyntiq.ico Klyntiq.exe.manifest || goto failed
"tcc\tcc.exe" -run "setup\pack.c" "%OUT%\Setup.exe" klyntiq.ico Klyntiq.exe.manifest "%OUT%\Klyntiq.exe" klyntiq.ico "%OUT%\Uninstall.exe" || goto failed

move /y "%OUT%\Setup.exe" "KlyntiqSetup.exe" >nul
if errorlevel 1 (
    echo [X] KlyntiqSetup.exe can't be replaced. Close it and try again.
    goto end
)
del /q "%OUT%\*.exe" 2>nul
rmdir "%OUT%" 2>nul
echo [OK] KlyntiqSetup.exe is ready
echo.
echo  You can copy this one file to other PCs.
echo.
set "RESULT=0"
if /i "%~1"=="nopause" goto end
choice /c YN /m "Start the setup now"
if errorlevel 2 exit /b 0
start "" "%~dp0KlyntiqSetup.exe"
exit /b 0

:missing
echo [X] The src or setup folder is missing. If this is a zip file, extract all of it first.
goto end

:failed
echo [X] The setup was not made. The reason is shown above.

:end
if /i not "%~1"=="nopause" pause
exit /b %RESULT%
