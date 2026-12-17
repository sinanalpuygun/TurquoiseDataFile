@echo off
setlocal

set "BUILD_DIR=build"
set "DIST_DIR=dist\tqdf-package"

set "GEN_ARGS="
where ninja >nul 2>&1
if %errorlevel%==0 set "GEN_ARGS=-G Ninja"

cmake -B "%BUILD_DIR%" %GEN_ARGS% -DTQDF_BUILD_TESTS=OFF -DTQDF_MODE=RUN
if errorlevel 1 goto :fail

cmake --build "%BUILD_DIR%"
if errorlevel 1 goto :fail

cmake --install "%BUILD_DIR%" --prefix "%DIST_DIR%"
if errorlevel 1 goto :fail

echo [BUILD] Complete. Package: %DIST_DIR%
exit /b 0

:fail
echo [BUILD] Package build failed.
exit /b 1