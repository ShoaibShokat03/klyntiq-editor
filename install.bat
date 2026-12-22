@echo off
setlocal
title Klyntiq - install
cd /d "%~dp0"
echo.
echo  Klyntiq code editor installer
echo  -----------------------------
echo.
call "%~dp0build.bat" || (echo [X] Build failed. & pause & exit /b 1)
set "EXE=%~dp0Klyntiq.exe"

powershell -NoProfile -Command "$s=(New-Object -ComObject WScript.Shell).CreateShortcut([Environment]::GetFolderPath('Programs')+'\Klyntiq.lnk');$s.TargetPath='%EXE%';$s.WorkingDirectory='%~dp0';$s.IconLocation='%~dp0klyntiq.ico';$s.Description='Small, fast code editor';$s.Save()" && echo [OK] Start Menu shortcut created

choice /c YN /m "Add a Desktop shortcut"
if not errorlevel 2 (
    powershell -NoProfile -Command "$s=(New-Object -ComObject WScript.Shell).CreateShortcut([Environment]::GetFolderPath('Desktop')+'\Klyntiq.lnk');$s.TargetPath='%EXE%';$s.WorkingDirectory='%~dp0';$s.IconLocation='%~dp0klyntiq.ico';$s.Description='Small, fast code editor';$s.Save()" && echo [OK] Desktop shortcut created
)

echo.
echo  Done. Starting Klyntiq...
start "" "%EXE%"
exit /b 0
