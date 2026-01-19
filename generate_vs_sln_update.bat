@echo off
setlocal enabledelayedexpansion

echo ========================================
echo SimpleLogView - Visual Studio Solution Generator
echo ========================================
echo.

REM Set default values
set "QT_VERSION=6.10.1"
set "VS_YEAR=2026"
set "GENERATOR_NAME=Visual Studio 18 2026"
set "ARCHITECTURE=x64"
set "BUILD_TYPE=Release"

echo Using Visual Studio !VS_YEAR! with generator: !GENERATOR_NAME!

:check_qt
echo.
echo Checking for Qt !QT_VERSION! installation...

REM Check Qt environment variables
if defined QTDIR (
    echo Using QTDIR environment variable: !QTDIR!
    set "QT_PATH=!QTDIR!"
) else if defined CMAKE_PREFIX_PATH (
    echo Using CMAKE_PREFIX_PATH environment variable: !CMAKE_PREFIX_PATH!
    set "QT_PATH=!CMAKE_PREFIX_PATH!"
) else (
    REM Check your newly installed Qt path
    if exist "C:\Qt\!QT_VERSION!\msvc2022_64" (
        set "QT_PATH=C:\Qt\!QT_VERSION!\msvc2022_64"
        echo Found Qt MSVC 2022 64-bit at: !QT_PATH!
    ) else if exist "E:\Qt\!QT_VERSION!\msvc2022_64" (
        set "QT_PATH=E:\Qt\!QT_VERSION!\msvc2022_64"
        echo Found Qt MSVC 2022 64-bit at: !QT_PATH!
    ) else if exist "C:\Qt\!QT_VERSION!\msvc2019_64" (
        set "QT_PATH=C:\Qt\!QT_VERSION!\msvc2019_64"
        echo Found Qt MSVC 2019 64-bit at: !QT_PATH!
    ) else if exist "E:\Qt\!QT_VERSION!\msvc2019_64" (
        set "QT_PATH=E:\Qt\!QT_VERSION!\msvc2019_64"
        echo Found Qt MSVC 2019 64-bit at: !QT_PATH!
    ) else (
        echo ERROR: Qt !QT_VERSION! with MSVC compiler not found.
        echo Expected to find Qt at: C:\Qt\!QT_VERSION!\msvc2022_64
        echo Your Qt installation was reported at: C:\Qt\6.10.1\msvc2022_64
        pause
        exit /b 1
    )
)

REM Verify Qt path exists and contains necessary files
if not exist "!QT_PATH!\lib\cmake\Qt6" (
    echo ERROR: Qt installation appears incomplete or invalid at: !QT_PATH!
    echo Expected to find lib\cmake\Qt6 directory.
    pause
    exit /b 1
)

echo.
echo Checking for CMake...
where cmake >nul 2>&1
if !errorlevel! neq 0 (
    echo ERROR: CMake not found in PATH
    echo Please install CMake ^(version 3.20 or higher^) and ensure it's in your PATH.
    pause
    exit /b 1
)

echo CMake found.
cmake --version

REM Clean and create build directory
echo.
echo Cleaning and creating build directory...
if exist "build" rmdir /s /q build
mkdir build
cd build

REM Use CMake to generate Visual Studio solution
echo.
echo Generating Visual Studio solution with CMake...
echo Generator: !GENERATOR_NAME!
echo Architecture: !ARCHITECTURE!
echo Qt Path: !QT_PATH!

cmake -G "!GENERATOR_NAME!" -A !ARCHITECTURE! ^
    -DCMAKE_PREFIX_PATH="!QT_PATH!" ^
    -DCMAKE_BUILD_TYPE=!BUILD_TYPE! ^
    -DCMAKE_CXX_STANDARD=20 ^
    -DCMAKE_CXX_STANDARD_REQUIRED=ON ^
    ..

if !errorlevel! neq 0 (
    echo.
    echo ERROR: CMake generation failed.
    echo Please check the above error messages for details.
    cd ..
    pause
    exit /b 1
)

echo.
echo SUCCESS: Visual Studio solution generated successfully!
echo.
echo Generated files are located in the 'build' directory:
echo - SimpleLogView.sln ^(Visual Studio solution^)
echo - SimpleLogView.vcxproj ^(Main project file^)
echo.
echo To build:
echo 1. Open build\SimpleLogView.sln in Visual Studio !VS_YEAR!
echo 2. Select Configuration ^(Debug or Release^) and Architecture ^(x64^)
echo 3. Build ^> Build Solution or press Ctrl+Shift+B
echo.
echo Or build from command line:
echo cd build
echo cmake --build . --config !BUILD_TYPE!
echo.

echo Checking for solution file...
if exist "SimpleLogView.sln" (
    echo Solution file found: SimpleLogView.sln
) else (
    echo WARNING: Solution file not found in expected location
)

cd ..
echo.
echo Solution generation completed successfully!
echo You can now open E:\SimpleLogview\SimpleLogView\build\SimpleLogView.sln in Visual Studio
pause