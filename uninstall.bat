@echo off
setlocal
title Klyntiq - uninstall
cd /d "%~dp0"
echo.
echo  Klyntiq uninstaller
echo  -------------------
echo.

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
pause
exit /b 1

:closed
powershell -NoProfile -Command "'Programs','Desktop' | ForEach-Object { $f=[Environment]::GetFolderPath($_)+'\Klyntiq.lnk'; if (Test-Path -LiteralPath $f) { Remove-Item -LiteralPath $f } }"
if errorlevel 1 (echo [X] Could not remove a shortcut.) else (echo [OK] Shortcuts removed)

if exist "Klyntiq.exe" del /q "Klyntiq.exe"
if exist "Klyntiq.exe" (echo [X] Could not delete Klyntiq.exe.) else (echo [OK] Klyntiq.exe removed)

echo.
echo  Your projects were not touched.
echo  Settings and unsaved text are still in the "data" folder here.
echo  Delete this folder if you don't need them. To use Klyntiq again, run install.bat.
echo.
pause
exit /b 0
