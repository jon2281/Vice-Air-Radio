@echo off
setlocal
cd /d "%~dp0" || exit /b 1
set "csc=%SystemRoot%\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
if not exist "%csc%" exit /b 2
if exist "out" (
  echo Use a fresh folder to avoid overwriting the last build.
  exit /b 3
)
mkdir out || exit /b 4
set "flags=/nologo /codepage:65001 /optimize+ /platform:x64 /warnaserror+ /r:System.Web.Extensions.dll /r:System.Windows.Forms.dll /r:System.Drawing.dll"
"%csc%" %flags% /target:winexe /out:out\ViceAirCheck.exe Check.cs Window.cs || exit /b 5
"%csc%" %flags% /target:exe /main:Tests /out:out\OfflineChecks.exe Check.cs Window.cs Tests.cs || exit /b 6
out\OfflineChecks.exe || exit /b 7
echo Ready in out\ViceAirCheck.exe
