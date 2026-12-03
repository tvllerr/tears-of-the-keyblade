@echo off
rem Tears of the Keyblade installer (Sora in Tears of the Kingdom): shows the installer window, run by the python of your
rem TotK Recomp build kit (start.ps1 finds it). Nothing else needs to be installed.
powershell.exe -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File "%~dp0tools\installer\start.ps1"
