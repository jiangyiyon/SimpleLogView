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

echo.
echo Testing generator compatibility...
cmake -G "!GENERATOR_NAME!" -N -S . -B build_test 2>nul
if !errorlevel! neq 0 (
    echo WARNING: Generator "!GENERATOR_NAME!" not supported by this CMake version.
    echo Trying alternative generators...
    cmake -G "Visual Studio 17 2022" -N -S . -B build_test 2>nul
    if !errorlevel! equ 0 (
        echo Found alternative: Visual Studio 17 2022
        set "GENERATOR_NAME=Visual Studio 17 2022"
        set "VS_YEAR=2022"
    ) else (
        echo ERROR: No compatible Visual Studio generator found
        rmdir /s /q build_test 2>nul
        pause
        exit /b 1
    )
)
rmdir /s /q build_test 2>nul
echo Using generator: !GENERATOR_NAME!

REM Set environment variables for network
set "GIT_SSL_NO_VERIFY=1"
set "GIT_TERMINAL_PROMPT=0"

REM Create a toolchain file to disable Vulkan
echo set(CMAKE_DISABLE_FIND_PACKAGE_Vulkan TRUE) > disable_vulkan.cmake
echo set(CMAKE_DISABLE_FIND_PACKAGE_WrapVulkanHeaders TRUE) >> disable_vulkan.cmake
echo set(CMAKE_DISABLE_FIND_PACKAGE_WrapVulkanHeaders-glslangValidator TRUE) >> disable_vulkan.cmake

REM Clean and create build directory
echo.
echo Cleaning and creating build directory...
if exist "build" (
    echo Removing existing build directory...
    rmdir /s /q build
)
echo Creating build directory...
mkdir build
cd build

REM Use CMake to generate Visual Studio solution
echo.
echo Generating Visual Studio solution with CMake...
echo Generator: !GENERATOR_NAME!
echo Architecture: !ARCHITECTURE!
echo Qt Path: !QT_PATH!

cmake -G "!GENERATOR_NAME!" -A !ARCHITECTURE! ^
    -DCMAKE_TOOLCHAIN_FILE=../disable_vulkan.cmake ^
    -DCMAKE_PREFIX_PATH="!QT_PATH!" ^
    -DCMAKE_CXX_STANDARD=20 ^
    -DCMAKE_CXX_STANDARD_REQUIRED=ON ^
    -DCMAKE_BUILD_TYPE=!BUILD_TYPE! ^
    -DQT_NO_CREATE_VERSIONLESS_FUNCTIONS=ON ^
    -DQT_NO_CREATE_VERSIONLESS_TARGETS=ON ^
    -DFETCHCONTENT_TRY_FIND_PACKAGE_MODE=NEVER ^
    -DFETCHCONTENT_FULLY_DISCONNECTED=OFF ^
    -DFETCHCONTENT_UPDATES_DISCONNECTED=OFF ^
    ..

if !errorlevel! neq 0 (
    echo.
    echo ERROR: CMake generation failed.
    echo.
    if exist "googletest" (
        echo This appears to be a configuration error other than Google Test.
        echo Please check the above error messages for details.
    ) else (
        echo The error is likely related to Google Test download failure.
        echo.
        echo SOLUTION 1: Run download_googletest.bat to manually download Google Test
        echo SOLUTION 2: Try running this script again (network may be temporarily unavailable)
        echo SOLUTION 3: Manually download from:
        echo   https://github.com/google/googletest/archive/refs/tags/release-1.12.1.zip
        echo   Extract to: E:\SimpleLogview\SimpleLogView\googletest
    )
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
echo 2. Select Configuration ^(Debug or Release^) and Platform ^(x64^)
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
echo Cleaning up temporary files...
del disable_vulkan.cmake 2>nul
echo Solution generation completed successfully!
echo You can now open E:\SimpleLogview\SimpleLogView\build\SimpleLogView.sln in Visual Studio
pause