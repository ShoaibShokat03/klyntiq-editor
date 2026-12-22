@echo off
setlocal
title Klyntiq - install
cd /d "%~dp0"
echo.
echo  Klyntiq code editor installer
echo  -----------------------------
echo.

call "%~dp0build.bat" nopause
if errorlevel 1 (
    echo.
    echo [X] Klyntiq was not installed.
    pause
    exit /b 1
)
title Klyntiq - install

call :shortcut Programs "Start Menu"

choice /c YN /m "Add a Desktop shortcut"
if errorlevel 2 goto start
call :shortcut Desktop "Desktop"

:start
echo.
echo  Done. Starting Klyntiq...
start "" "%~dp0Klyntiq.exe"
exit /b 0

rem The folder is passed as a variable, so any folder name works.
:shortcut
set "KLYNTIQ=%~dp0"
powershell -NoProfile -Command "$ErrorActionPreference='Stop'; $s=(New-Object -ComObject WScript.Shell).CreateShortcut([Environment]::GetFolderPath('%~1')+'\Klyntiq.lnk'); $s.TargetPath=$env:KLYNTIQ+'Klyntiq.exe'; $s.WorkingDirectory=$env:KLYNTIQ; $s.IconLocation=$env:KLYNTIQ+'klyntiq.ico'; $s.Description='Small, fast code editor'; $s.Save()"
if errorlevel 1 (echo [X] Could not create the %~2 shortcut.) else (echo [OK] %~2 shortcut created)
exit /b 0
