@echo off
setlocal EnableExtensions
set "ROOT=%~dp0"
set "SOURCE=%ROOT%watch_time.db.migrated"
if not exist "%SOURCE%" (
  echo ERROR: source database not found: %SOURCE%
  pause
  exit /b 1
)

for %%D in ("%APPDATA%\com.icedream.watchtime" "%APPDATA%\WatchTime") do (
  if not exist "%%~D" mkdir "%%~D"
  if exist "%%~D\watch_time.db" copy /Y "%%~D\watch_time.db" "%%~D\watch_time.db.before-migration.db" >nul
  copy /Y "%SOURCE%" "%%~D\watch_time.db" >nul
  echo Database copied to %%~D\watch_time.db
)

echo Migration completed. Restart WatchTime.
pause
