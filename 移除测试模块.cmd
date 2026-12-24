@echo off
cd /d "%~dp0"
powershell.exe -NoProfile -File "%~dp0provider\TestSession.ps1" -Mode Remove
pause
