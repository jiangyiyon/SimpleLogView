@echo off
REM Build script for SimpleLogView on Windows
REM Requires: Qt 6.10.1, CMake 3.20+, MinGW 64-bit

echo ========================================
echo SimpleLogView Build Script (Windows)
echo ========================================
echo.

REM Check for compiler
echo Checking for compiler...
where gcc.exe >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo [ERROR] C++ compiler not found!
    echo.
    echo Please install MinGW-w64 compiler:
    echo   Option 1: Install MSYS2 (recommended) - see INSTALL_COMPILER.md
    echo   Option 2: Download standalone MinGW-w64 from winlibs.com
    echo.
    pause
    exit /b 1
)

echo [OK] Compiler found: gcc
where gcc.exe
echo.

REM Check for CMake
echo Checking for CMake...
where cmake.exe >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo [ERROR] CMake not found!
    echo Please install CMake 3.20 or higher from https://cmake.org/download/
    pause
    exit /b 1
)

cmake --version | findstr "cmake version"
echo.

REM Check Qt installation
echo Checking Qt installation...
set QT_PATH=E:\Qt\6.10.1\mingw_64
if not exist "%QT_PATH%" (
    echo [ERROR] Qt path not found: %QT_PATH%
    echo Please update QT_PATH in this script with your Qt installation path.
    pause
    exit /b 1
)

echo [OK] Qt directory exists
where qmake.exe | findstr "Qt"
if %ERRORLEVEL% neq 0 (
    echo [WARNING] qmake not in PATH, adding Qt bin to PATH...
)
echo.

REM Set Qt path
set PATH=%QT_PATH%\bin;%PATH%

REM Set CMAKE_PREFIX_PATH for Qt
set CMAKE_PREFIX_PATH=%QT_PATH%

echo Qt Path: %QT_PATH%
echo CMAKE_PREFIX_PATH: %CMAKE_PREFIX_PATH%
echo.

REM Create build directory if it doesn't exist
if not exist build mkdir build
cd build

echo ========================================
echo Configuring CMake...
echo ========================================
cmake -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release ..
if %ERRORLEVEL% neq 0 (
    echo.
    echo [ERROR] CMake configuration failed!
    echo.
    echo Common solutions:
    echo   1. Install MinGW compiler - see INSTALL_COMPILER.md
    echo   2. Update compiler paths in CMakeLists.txt
    echo   3. Set CMAKE_C_COMPILER and CMAKE_CXX_COMPILER manually:
    echo      cmake -G "MinGW Makefiles" ^
    echo          -DCMAKE_C_COMPILER=C:\msys64\ucrt64\bin\gcc.exe ^
    echo          -DCMAKE_CXX_COMPILER=C:\msys64\ucrt64\bin\g++.exe ^
    echo          -DCMAKE_BUILD_TYPE=Release ..
    echo.
    pause
    exit /b 1
)

echo.
echo ========================================
echo Building...
echo ========================================
cmake --build . --config Release -- -j%NUMBER_OF_PROCESSORS%
if %ERRORLEVEL% neq 0 (
    echo.
    echo [ERROR] Build failed!
    echo.
    echo Check the error messages above for details.
    pause
    exit /b 1
)

echo.
echo ========================================
echo Build completed successfully!
echo ========================================
echo Executable location: bin\SimpleLogView.exe
echo.
pause
