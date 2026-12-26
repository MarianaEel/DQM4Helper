@echo off
setlocal
cd /d "%~dp0"
chcp 65001 >nul
set "ART="
for %%f in (library_hero.jpg logo.png 3.png 29.png 7.png 10.png) do if exist "data\home\%%f" call set "ART=%%ART%% /resource:data/home/%%f,home.%%f"
"%windir%\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:winexe /optimize+ /warnaserror+ /lib:"%windir%\Microsoft.NET\Framework64\v4.0.30319\WPF" /r:System.Drawing.dll /r:System.Windows.Forms.dll /r:Microsoft.CSharp.dll /r:PresentationCore.dll /r:WindowsBase.dll /r:System.Xaml.dll /r:System.IO.Compression.dll /resource:tools/package-files.txt,journal.package /r:System.Web.Extensions.dll /win32icon:src\launcher.ico /resource:data/meadow.png,journal.meadow.png %ART% /out:原野手记.exe src\Launcher.cs src\Home.cs src\Artwork.cs src\Portraits.cs src\Updater.cs src\UpdatePackage.cs
exit /b %errorlevel%
