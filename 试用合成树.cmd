@echo off
setlocal
chcp 65001 >nul
if exist "%~dp0配队助手.exe" goto launch
echo 请先在项目目录运行 build.cmd workshop
pause
exit /b 1

:launch
start "" "%~dp0配队助手.exe" --tree
