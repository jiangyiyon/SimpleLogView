@echo off
setlocal enabledelayedexpansion

echo ========================================
echo SimpleLogView - Visual Studio 2026 Solution Generator
echo ========================================
echo.

REM 设置默认值
set "QT_VERSION=6.10.1"
set "VS_YEAR=2026"
set "GENERATOR_NAME=Visual Studio 19 2026"
set "ARCHITECTURE=x64"
set "BUILD_TYPE=Release"

REM 检查是否已安装Visual Studio 2026
echo Checking for Visual Studio %VS_YEAR% installation...
reg query "HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\VisualStudio\%VS_YEAR%.0\Setup\VC" /v ProductDir >nul 2>&1
if !errorlevel! equ 0 (
    echo Found Visual Studio %VS_YEAR% installation
    goto :check_qt
)

REM 如果没找到VS 2026，则检查是否有VS 2024 (最接近的版本)
echo Visual Studio %VS_YEAR% not found, checking for VS 2024...
reg query "HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\VisualStudio\18.0\Setup\VC" /v ProductDir >nul 2>&1
if !errorlevel! equ 0 (
    echo Found Visual Studio 2024 installation
    set "VS_YEAR=2024"
    set "GENERATOR_NAME=Visual Studio 18 2024"
    goto :check_qt
)

REM 检查是否有VS 2022
echo Visual Studio %VS_YEAR% not found, checking for VS 2022...
reg query "HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\VisualStudio\17.0\Setup\VC" /v ProductDir >nul 2>&1
if !errorlevel! equ 0 (
    echo Found Visual Studio 2022 installation
    set "VS_YEAR=2022"
    set "GENERATOR_NAME=Visual Studio 17 2022"
    goto :check_qt
)

REM 检查是否有VS 2019
echo Visual Studio 2022 not found, checking for VS 2019...
reg query "HKEY_LOCAL_MACHINE\SOFTWARE\WOW6432Node\Microsoft\VisualStudio\16.0\Setup\VC" /v ProductDir >nul 2>&1
if !errorlevel! equ 0 (
    echo Found Visual Studio 2019 installation
    set "VS_YEAR=2019"
    set "GENERATOR_NAME=Visual Studio 16 2019"
    goto :check_qt
)

echo ERROR: No supported Visual Studio version found ^(VS 2019, 2022, 2024, or 2026^)
echo Please install Visual Studio %VS_YEAR% or a supported earlier version.
pause
exit /b 1

:check_qt
echo.
echo Checking for Qt %QT_VERSION% installation...

REM 检查Qt环境变量
if defined QTDIR (
    echo Using QTDIR environment variable: !QTDIR!
    set "QT_PATH=!QTDIR!"
) else if defined CMAKE_PREFIX_PATH (
    echo Using CMAKE_PREFIX_PATH environment variable: !CMAKE_PREFIX_PATH!
    set "QT_PATH=!CMAKE_PREFIX_PATH!"
) else (
    REM 尝试常见安装位置
    if exist "C:\Qt\%QT_VERSION%\msvc2022_64" (
        set "QT_PATH=C:\Qt\%QT_VERSION%\msvc2022_64"
        echo Found Qt at: !QT_PATH!
    ) else if exist "C:\Qt\%QT_VERSION%\msvc2019_64" (
        set "QT_PATH=C:\Qt\%QT_VERSION%\msvc2019_64"
        echo Found Qt at: !QT_PATH!
    ) else if exist "E:\Qt\%QT_VERSION%\msvc2022_64" (
        set "QT_PATH=E:\Qt\%QT_VERSION%\msvc2022_64"
        echo Found Qt at: !QT_PATH!
    ) else if exist "E:\Qt\%QT_VERSION%\msvc2019_64" (
        set "QT_PATH=E:\Qt\%QT_VERSION%\msvc2019_64"
        echo Found Qt at: !QT_PATH!
    ) else (
        echo ERROR: Qt %QT_VERSION% not found in common locations.
        echo Please install Qt %QT_VERSION% with MSVC compiler support.
        echo Make sure to select the MSVC version that matches your Visual Studio version.
        pause
        exit /b 1
    )
)

REM 验证Qt路径是否存在且包含必要的文件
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

REM 创建构建目录
echo.
echo Creating build directory...
if not exist "build" mkdir build
cd build

REM 使用CMake生成Visual Studio解决方案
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
echo Press any key to exit...
pause >nul