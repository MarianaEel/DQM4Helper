@echo off
setlocal
cd /d "%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%i"
if not defined VSROOT exit /b 1
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
if not exist build mkdir build
if "%DQM4_PUBLIC_BUILD%"=="1" set "CL=%CL% /DDQM4_PUBLIC_BUILD"
if /i "%~1"=="checks" goto checks
if /i "%~1"=="workshop" goto workshop
cl /nologo /utf-8 /std:c++20 /bigobj /EHsc /W4 /WX /MT /O2 /DUNICODE /D_UNICODE tests\controls.cpp /Fobuild\controls.obj /Febuild\Controls-Tests.exe gdiplus.lib gdi32.lib user32.lib || exit /b 1
build\Controls-Tests.exe || exit /b 1
cl /nologo /utf-8 /std:c++20 /EHsc /W4 /WX /MT /O2 examples\feed.cpp /Fobuild\feed.obj /Febuild\DQM4-Feed.exe || exit /b 1
cl /nologo /utf-8 /std:c++20 /EHsc /W4 /WX /MT /O2 tests\local.cpp /Fobuild\local.obj /Febuild\Local-Tests.exe || exit /b 1
build\Local-Tests.exe || exit /b 1
cl /nologo /utf-8 /std:c++20 /bigobj /EHsc /W4 /WX /MT /O2 /DUNICODE /D_UNICODE src\player.cpp /Fobuild\player.obj /Febuild\DQM4-Overlay.exe gdiplus.lib gdi32.lib user32.lib || exit /b 1
cl /nologo /utf-8 /std:c++20 /EHsc /W4 /WX /MT /O2 src\probe.cpp /Fobuild\probe.obj /Febuild\DQM4-Check.exe version.lib || exit /b 1
cl /nologo /utf-8 /std:c++20 /EHsc /W4 /WX /MT /O2 /DUNICODE /D_UNICODE src\replay.cpp /Fobuild\replay.obj /Febuild\DQM4-Replay.exe gdiplus.lib gdi32.lib user32.lib /link /SUBSYSTEM:WINDOWS || exit /b 1
cl /nologo /utf-8 /std:c++20 /EHsc /W4 /WX /MT /O2 /DDQM4_SAMPLE examples\inspect.cpp /Fobuild\inspect.obj /Febuild\DQM4-Inspect.exe || exit /b 1
build\DQM4-Inspect.exe > build\sample.jsonl || exit /b 1
cl /nologo /utf-8 /std:c++20 /EHsc /W4 /WX /MT /O2 tests\sdk.cpp /Fobuild\sdk.obj /Febuild\SDK-Tests.exe || exit /b 1
build\SDK-Tests.exe || exit /b 1
if exist build\flat-reference\overlay.h (
    cl /nologo /utf-8 /std:c++20 /EHsc /W4 /WX /MT /O2 /DDQM4_HOST_TYPES /Ibuild\flat-reference tests\local.cpp /Fobuild\hostlocal.obj /Febuild\HostLocal-Tests.exe || exit /b 1
    build\HostLocal-Tests.exe || exit /b 1
    cl /nologo /utf-8 /std:c++20 /EHsc /W4 /WX /MT /O2 /DDQM4_HOST_TYPES /Ibuild\flat-reference tests\sdk.cpp /Fobuild\host.obj /Febuild\Host-Tests.exe || exit /b 1
    build\Host-Tests.exe || exit /b 1
)
call launcher-build.cmd || exit /b 1
build\DQM4-Check.exe --test
exit /b %errorlevel%

:checks
if not exist build\checks mkdir build\checks
cl /nologo /utf-8 /std:c++20 /bigobj /EHsc /W4 /WX /MT /Od /DUNICODE /D_UNICODE tests\controls.cpp /Fobuild\checks\controls.obj /Febuild\checks\Controls-Tests.exe gdiplus.lib gdi32.lib user32.lib
exit /b %errorlevel%

:workshop
chcp 65001 >nul
rc /nologo /fobuild\workshop.res src\workshop.rc || exit /b 1
cl /nologo /utf-8 /std:c++20 /bigobj /EHsc /W4 /WX /MT /O2 /DUNICODE /D_UNICODE /DDQM4_STANDALONE_TEAM src\player.cpp /Fobuild\workshop.obj /Fe"配队助手.exe" build\workshop.res gdiplus.lib gdi32.lib user32.lib /link /SUBSYSTEM:WINDOWS /ENTRY:wmainCRTStartup
exit /b %errorlevel%
