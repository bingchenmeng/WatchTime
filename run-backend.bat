@echo off
setlocal EnableExtensions
set "ROOT=%~dp0"
set "EXE=%ROOT%build-windows\Release\WatchTime.exe"
if not exist "%EXE%" set "EXE=%ROOT%WatchTime.exe"
if not exist "%EXE%" set "EXE=D:\WatchTime\WatchTime.exe"
if not exist "%EXE%" (
 echo ERROR: WatchTime.exe not found.
 echo Checked:
 echo %ROOT%build-windows\Release\WatchTime.exe
 echo %ROOT%WatchTime.exe
 echo D:\WatchTime\WatchTime.exe
 pause
 exit /b 1
)
set "CONFIG=%ROOT%config.json"
if not exist "%CONFIG%" set "CONFIG=D:\WatchTime\config.json"
set "WATCHTIME_CONFIG_PATH=%CONFIG%"
cd /d "%~dp0"
echo Starting backend:
echo %EXE%
echo Config: %WATCHTIME_CONFIG_PATH%
"%EXE%"
echo Backend exited with code %ERRORLEVEL%
pause
