@echo off
setlocal
cd /d "%~dp0"
start "" /b build\DQM4-Feed.exe --test-demo
build\DQM4-Overlay.exe --test-replay
if errorlevel 1 (
  echo Replay check failed. Close other providers and retry.
  pause
  exit /b 1
)
exit /b 0
