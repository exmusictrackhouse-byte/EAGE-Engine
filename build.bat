@echo off
setlocal
cd /d "%~dp0"
where cmake >nul 2>&1
if errorlevel 1 goto fail
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "GEN=Visual Studio 18 2026"
if not exist "%VSWHERE%" goto configure
"%VSWHERE%" -latest -products * -version "[18.0,19.0)" -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath > "%TEMP%\eage_vs_detect.txt"
for /f "usebackq delims=" %%V in ("%TEMP%\eage_vs_detect.txt") do goto configure
"%VSWHERE%" -latest -products * -version "[17.0,18.0)" -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath > "%TEMP%\eage_vs_detect.txt"
for /f "usebackq delims=" %%V in ("%TEMP%\eage_vs_detect.txt") do set "GEN=Visual Studio 17 2022"
:configure
echo Using %GEN%
cmake -S . -B build -G "%GEN%" -A x64
if errorlevel 1 goto fail
cmake --build build --config Release
if errorlevel 1 goto fail
echo Build OK: build\Release\EAGE.exe
ctest --test-dir build -C Release --output-on-failure
if errorlevel 1 goto fail
pause
exit /b 0
:fail
echo Build failed. Send the error log.
pause
exit /b 1
