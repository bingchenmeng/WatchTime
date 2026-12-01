@echo off
setlocal EnableExtensions
set "ROOT=%~dp0"
set "OUT=%ROOT%"
echo [1/4] Building frontend...
cd /d "%ROOT%frontend"
call npm install
if errorlevel 1 exit /b 1
call npm run build
if errorlevel 1 exit /b 1
echo [2/4] Building Windows backend...
cd /d "%ROOT%"
cmake -S . -B build-windows -G "Visual Studio 17 2022" -A x64
if errorlevel 1 exit /b 1
cmake --build build-windows --config Release
if errorlevel 1 exit /b 1
if not exist "%ROOT%frontend\src-tauri\binaries" mkdir "%ROOT%frontend\src-tauri\binaries"
copy /Y "%ROOT%build-windows\Release\WatchTime.exe" "%ROOT%frontend\src-tauri\binaries\WatchTime-x86_64-pc-windows-msvc.exe"
if errorlevel 1 exit /b 1
echo [3/4] Building Tauri installer...
cd /d "%ROOT%frontend"
call npm run tauri:build
if errorlevel 1 exit /b 1
echo [4/4] Copying installers to project root...
copy /Y "src-tauri\target\release\bundle\nsis\*.exe" "%OUT%"
copy /Y "src-tauri\target\release\bundle\msi\*.msi" "%OUT%"
copy /Y "%ROOT%README_WINDOWS.md" "%OUT%"
echo Build completed.
echo Output directory: %OUT%
pause
