@echo off
setlocal
cd /d "%~dp0"
call "%~dp0build-windows-watchtime.bat"
echo Exit code: %ERRORLEVEL%
pause
