@echo off
title Klyntiq - uninstall
rem A normal close, so unsaved text is kept in the data folder.
taskkill /im Klyntiq.exe >nul 2>&1
powershell -NoProfile -Command "Remove-Item -ErrorAction SilentlyContinue ([Environment]::GetFolderPath('Programs')+'\Klyntiq.lnk'), ([Environment]::GetFolderPath('Desktop')+'\Klyntiq.lnk')"
echo [OK] Shortcuts removed. Your projects were not touched.
echo      Unsaved text and settings are in the "data" folder here. You can delete this folder when you don't need them.
pause
