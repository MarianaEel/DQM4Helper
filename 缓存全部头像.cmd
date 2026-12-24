@echo off
setlocal
cd /d "%~dp0"
chcp 65001 >nul
set "PY="
if exist "%USERPROFILE%\miniconda3\python.exe" set "PY=%USERPROFILE%\miniconda3\python.exe"
if not defined PY if exist "%USERPROFILE%\anaconda3\python.exe" set "PY=%USERPROFILE%\anaconda3\python.exe"
if not defined PY for %%i in (python.exe) do set "PY=%%~$PATH:i"
if not defined PY (
    echo 未找到 Python 3，请先安装 Python 3 及 Pillow（支持 WebP）。
    pause
    exit /b 1
)
echo 正在将全部怪物头像缓存到本地 build\wiki-icons ...
echo 已缓存的头像会自动跳过，可随时关闭窗口中断，下次运行自动续传。
echo.
"%PY%" -I src\wiki_icons.py --all
echo.
if %errorlevel%==0 (
    echo 全部头像已缓存完成！游戏内离线即可秒开显示。
) else (
    echo 部分头像下载失败，可重新运行本脚本续传。
)
pause
exit /b %errorlevel%
