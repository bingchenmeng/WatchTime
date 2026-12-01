@echo off
setlocal EnableExtensions
set "ROOT=%~dp0"
set "OUT=%ROOT%"
set "VCPKG_FORCE_SYSTEM_BINARIES="
rem Locate Rust/Cargo for Tauri when the batch file is launched by Explorer.
where cargo >nul 2>&1
if errorlevel 1 if exist "%USERPROFILE%\.cargo\bin\cargo.exe" set "PATH=%USERPROFILE%\.cargo\bin;%PATH%"
if not exist "%USERPROFILE%\.cargo\bin\cargo.exe" if exist "C:\Users\%USERNAME%\.cargo\bin\cargo.exe" set "PATH=C:\Users\%USERNAME%\.cargo\bin;%PATH%"
where cargo >nul 2>&1
if errorlevel 1 (
  echo ERROR: Cargo was not found.
  echo Install Rust with rustup, then reopen this window.
  echo Expected: %%USERPROFILE%%\.cargo\bin\cargo.exe
  pause
  exit /b 1
)
echo Using Cargo:
where cargo
set "VCPKG=%VCPKG_ROOT%"
if "%VCPKG%"=="" if exist "C:\vcpkg\vcpkg.exe" set "VCPKG=C:\vcpkg"
if "%VCPKG%"=="" if exist "D:\vcpkg\vcpkg.exe" set "VCPKG=D:\vcpkg"
if "%VCPKG%"=="" (
  echo ERROR: vcpkg was not found.
  pause
  exit /b 1
)
echo [0/4] Rebuilding C++ dependencies with Drogon SQLite support...
rem Remove the old Drogon package so the sqlite3 feature is really applied.
"%VCPKG%\vcpkg.exe" remove drogon:x64-windows --recurse
"%VCPKG%\vcpkg.exe" install drogon[sqlite3]:x64-windows sqlite3:x64-windows jsoncpp:x64-windows openssl:x64-windows zlib:x64-windows --recurse
if errorlevel 1 (
  echo ERROR: vcpkg install failed.
  pause
  exit /b 1
)
if not exist "%VCPKG%\installed\x64-windows\include\drogon\orm\DbClient.h" (
  echo ERROR: Drogon headers were not installed.
  pause
  exit /b 1
)
echo [1/4] Building frontend...
cd /d "%ROOT%frontend"
call npm install
if errorlevel 1 exit /b 1
call npm run build
if errorlevel 1 exit /b 1
echo [2/4] Building Windows backend...
cd /d "%ROOT%"
if exist "%ROOT%build-windows" rmdir /S /Q "%ROOT%build-windows"
cmake -S . -B build-windows -G "Visual Studio 17 2022" -A x64 -DCMAKE_TOOLCHAIN_FILE="%VCPKG%\scripts\buildsystems\vcpkg.cmake" -DCMAKE_PREFIX_PATH="%VCPKG%\installed\x64-windows" -DBUILD_ORM=ON -DBUILD_SQLITE=ON -DUSE_SQLITE3=ON
if errorlevel 1 exit /b 1
cmake --build build-windows --config Release
if errorlevel 1 exit /b 1
echo Copying backend executable...
if not exist "%ROOT%build-windows\Release\WatchTime.exe" (
  echo ERROR: backend executable not found.
  pause
  exit /b 1
)
if not exist "%ROOT%frontend\src-tauri\binaries" mkdir "%ROOT%frontend\src-tauri\binaries"
copy /Y "%ROOT%build-windows\Release\WatchTime.exe" "%ROOT%frontend\src-tauri\binaries\WatchTime-x86_64-pc-windows-msvc.exe"
if exist "D:\WatchTime" (
  copy /Y "%ROOT%build-windows\Release\WatchTime.exe" "D:\WatchTime\WatchTime.exe" >nul
  copy /Y "%ROOT%build-windows\Release\*.dll" "D:\WatchTime\" >nul
  copy /Y "%ROOT%config.json" "D:\WatchTime\config.json" >nul
  if not exist "D:\WatchTime\watch_time.db" copy /Y "%ROOT%watch_time.db.migrated" "D:\WatchTime\watch_time.db" >nul
)
if errorlevel 1 (
  echo ERROR: Cannot copy WatchTime.exe
  pause
  exit /b 1
)
echo Copying runtime DLLs...
if not exist "%VCPKG%\installed\x64-windows\bin\drogon.dll" (
  echo ERROR: drogon.dll not found in vcpkg runtime directory.
  echo Expected: %VCPKG%\installed\x64-windows\bin\drogon.dll
  pause
  exit /b 1
)
echo Copying all vcpkg runtime DLLs beside the sidecar...
if not exist "%VCPKG%\installed\x64-windows\bin" (
  echo ERROR: vcpkg runtime DLL directory not found.
  pause
  exit /b 1
)
for %%F in ("%VCPKG%\installed\x64-windows\bin\*.dll") do (
  copy /Y "%%~F" "%ROOT%frontend\src-tauri\binaries\" >nul
)
rem Some packages expose runtime DLLs in the tools directory.
for %%F in ("%VCPKG%\installed\x64-windows\tools\*.dll") do (
  if exist "%%~F" copy /Y "%%~F" "%ROOT%frontend\src-tauri\binaries\" >nul
)
if not exist "%ROOT%frontend\src-tauri\binaries\trantor.dll" (
  echo ERROR: trantor.dll was not copied.
  echo Check: %VCPKG%\installed\x64-windows\bin
  pause
  exit /b 1
)
echo [3/4] Building Tauri installer...
cd /d "%ROOT%frontend"
call npm run tauri:build
if errorlevel 1 exit /b 1
echo [4/4] Copying installers...
copy /Y "src-tauri\target\release\bundle\nsis\*.exe" "%OUT%"
copy /Y "src-tauri\target\release\bundle\msi\*.msi" "%OUT%"
copy /Y "%ROOT%README_WINDOWS.md" "%OUT%"
echo Build completed.
echo Output directory: %OUT%
pause
