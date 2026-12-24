@echo off
setlocal
cd /d "%~dp0.."
python provider\prepare.py || exit /b 1
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%i"
if not defined VSROOT exit /b 1
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
cd build\field
cl /nologo /O2 /MT /EHsc /W4 /WX /utf-8 /std:c++20 /I. /I..\..\src /I..\..\provider ..\..\tests\provider.cpp /Fe:..\Provider-Tests.exe version.lib user32.lib || exit /b 1
..\Provider-Tests.exe || exit /b 1
ml64 /nologo /c winhttp_proxy.asm || exit /b 1
cl /nologo /c /O2 /Gy /Gw /MT /EHsc /DNDEBUG /W3 /utf-8 /std:c++20 /I..\..\src /I..\..\provider main.cpp || exit /b 1
link /nologo /DLL /OPT:REF /OPT:ICF /DEF:winhttp.def /OUT:winhttp.dll main.obj winhttp_proxy.obj kernel32.lib user32.lib version.lib || exit /b 1
