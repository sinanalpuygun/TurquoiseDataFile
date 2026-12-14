@echo off
setlocal EnableDelayedExpansion

set "MODE=%~1"
if "%MODE%"=="" set "MODE=RUN"

if /I "%MODE%"=="TEST" set "MODE_UPPER=TEST"
if /I "%MODE%"=="DEV"  set "MODE_UPPER=DEV"
if /I "%MODE%"=="RUN"  set "MODE_UPPER=RUN"

if not defined MODE_UPPER (
    echo [BUILD] Invalid mode: %MODE% (Available: TEST, DEV, RUN)
    exit /b 1
)

set "BUILD_DIR=build"
set "DIST_DIR=dist\tqdf-package"

echo [BUILD] Mod: %MODE_UPPER%
cmake -B "%BUILD_DIR%" -DTQDF_MODE=%MODE_UPPER%
if errorlevel 1 goto :fail

cmake --build "%BUILD_DIR%"
if errorlevel 1 goto :fail

cmake --install "%BUILD_DIR%" --prefix "%DIST_DIR%"
if errorlevel 1 goto :fail

echo [BUILD] Complete. Paket: %DIST_DIR%
exit /b 0

:fail
echo [BUILD] The compilation or installation failed.
pause
exit /b 1