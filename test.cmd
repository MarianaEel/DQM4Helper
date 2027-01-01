@echo off
setlocal
cd /d "%~dp0"
set "PSModulePath="
powershell.exe -NoLogo -NoProfile -NonInteractive -ExecutionPolicy Bypass -File tests\Quick.ps1 %*
exit /b %errorlevel%
