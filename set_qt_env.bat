@echo off
REM Set Qt environment variables for SimpleLogView development
REM Usage: Run this script before building or running the application

echo Setting Qt 6.10.1 environment variables...
echo.

REM Qt installation path
set QT_PATH=E:\Qt\6.10.1\mingw_64

REM Add Qt tools to PATH
set PATH=%QT_PATH%\bin;%QT_PATH%\tools\mingw810_64\bin;%PATH%

REM Set CMAKE_PREFIX_PATH for CMake to find Qt
set CMAKE_PREFIX_PATH=%QT_PATH%

REM Set Qt_DIR for CMake
set Qt_DIR=%QT_PATH%\lib\cmake\Qt6

echo Environment variables set:
echo QT_PATH=%QT_PATH%
echo CMAKE_PREFIX_PATH=%CMAKE_PREFIX_PATH%
echo Qt_DIR=%Qt_DIR%
echo.

echo You can now build or run SimpleLogView
echo Build: build.bat
echo CMake: cmake -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
echo.
