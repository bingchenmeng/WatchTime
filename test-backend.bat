@echo off
setlocal
cd /d "%~dp0"
if not exist "build-windows\Release\WatchTime.exe" echo backend exe not found & pause & exit /b 1
"build-windows\Release\WatchTime.exe"
echo Backend exit code: %ERRORLEVEL%
pause
