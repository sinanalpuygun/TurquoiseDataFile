@echo off
setlocal EnableDelayedExpansion

set "OS_NAME=windows"

set "ARCH_RAW=%PROCESSOR_ARCHITECTURE%"
if /I "%ARCH_RAW%"=="AMD64" (
    set "ARCH_NAME=x64"
) else if /I "%ARCH_RAW%"=="ARM64" (
    set "ARCH_NAME=arm64"
) else (
    set "ARCH_NAME=%ARCH_RAW%"
)

set "TARGET_TAG=%OS_NAME%-%ARCH_NAME%"
set "BUILD_DIR=build-%TARGET_TAG%"
set "DIST_DIR=dist\tqdf-package-%TARGET_TAG%"

set "GENERATOR_ARGS="
where ninja >nul 2>&1
if %ERRORLEVEL% EQU 0 (
    set "GENERATOR_ARGS=-G Ninja"
)

if exist "%DIST_DIR%" rmdir /s /q "%DIST_DIR%"

cmake -B "%BUILD_DIR%" %GENERATOR_ARGS% ^
    -DTQDF_BUILD_TESTS=OFF ^
    -DTQDF_BUILD_SHARED=OFF ^
    -DTQDF_ENABLE_INSTALL=ON ^
    -DTQDF_MODE=RUN
if %ERRORLEVEL% NEQ 0 exit /b %ERRORLEVEL%

cmake --build "%BUILD_DIR%"
if %ERRORLEVEL% NEQ 0 exit /b %ERRORLEVEL%

cmake --install "%BUILD_DIR%" --prefix "%DIST_DIR%"
if %ERRORLEVEL% NEQ 0 exit /b %ERRORLEVEL%

echo [BUILD] Complete. Build: %BUILD_DIR% | Package: %DIST_DIR%