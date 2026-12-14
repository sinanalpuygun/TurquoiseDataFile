@echo off
echo Cmake Build...
cmake --build build

if %errorlevel% equ 0 (
    echo Build Correctly Run Project...
    echo ----------------------------------------
    echo           Turquoise Data Fİle          
    echo ----------------------------------------
    echo Project starting...
    pushd .\build
    TURQUOISEDataFile.exe
    set "APP_EXIT=%errorlevel%"
    popd
    echo.
    echo ----------------------------------------
    echo Project closed with exit code: %APP_EXIT%
    pause
) else (
    echo Build error!
    pause
)