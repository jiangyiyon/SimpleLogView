@echo off
REM Generate Visual Studio Solution from Developer Command Prompt
REM Usage: Run this from Visual Studio Developer Command Prompt
REM
REM To open Developer Command Prompt:
REM   - Visual Studio 2022: Start Menu ^> "Visual Studio 2022" ^> "Developer Command Prompt for VS 2022"
REM   - Visual Studio 2019: Start Menu ^> "Visual Studio 2019" ^> "Developer Command Prompt for VS 2019"

echo ========================================
echo Visual Studio Solution Generator (Developer Prompt)
echo ========================================
echo.

REM Verify we're in a VS Developer Command Prompt
where cl.exe >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo [WARNING] cl.exe not found in PATH
    echo.
    echo This script should be run from Visual Studio Developer Command Prompt.
    echo.
    echo To open Developer Command Prompt:
    echo   - VS 2022: Start Menu ^> "Visual Studio 2022" ^> "Developer Command Prompt for VS 2022"
    echo   - VS 2019: Start Menu ^> "Visual Studio 2019" ^> "Developer Command Prompt for VS 2019"
    echo.
    set /p CONTINUE="Continue anyway? (Y/N): "
    if /i not "%CONTINUE%"=="Y" (
        exit /b 1
    )
)

echo [OK] VS Developer Command Prompt detected
where cl.exe | findstr "Compiler"
echo.

REM Check Qt installation
echo Checking Qt 6.10.1 installation...
set QT_PATH=E:\Qt\6.10.1\mingw_64
if exist "E:\Qt\6.10.1\msvc2019_64" (
    echo [INFO] MSVC Qt version found: E:\Qt\6.10.1\msvc2019_64
    echo.
    set /p USE_MSVC_QT="Use MSVC Qt version instead? (Y/N): "
    if /i "%USE_MSVC_QT%"=="Y" (
        set QT_PATH=E:\Qt\6.10.1\msvc2019_64
        echo Using MSVC Qt version.
    )
)

if not exist "%QT_PATH%" (
    echo [ERROR] Qt path not found: %QT_PATH%
    echo Please update QT_PATH in this script with your Qt installation path.
    pause
    exit /b 1
)

echo [OK] Qt directory exists
echo Qt Path: %QT_PATH%
echo.

REM Check CMake
where cmake.exe >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo [ERROR] CMake not found in PATH
    echo Please install CMake 3.20 or higher from https://cmake.org/download/
    pause
    exit /b 1
)

cmake --version | findstr "cmake version"
echo.

REM Create build directory
echo Generating Visual Studio Solution...
echo.
if not exist build mkdir build
cd build

REM Detect Visual Studio version
set CMAKE_GENERATOR=
echo Detecting Visual Studio version...
where cl.exe 2>&1 | findstr /C:"19.00" >nul
if %ERRORLEVEL% equ 0 (
    echo Found: Visual Studio 2019
    set CMAKE_GENERATOR="Visual Studio 16 2019"
)
where cl.exe 2>&1 | findstr /C:"19.1" >nul
if %ERRORLEVEL% equ 0 (
    echo Found: Visual Studio 2019
    set CMAKE_GENERATOR="Visual Studio 16 2019"
)
where cl.exe 2>&1 | findstr /C:"19.2" >nul
if %ERRORLEVEL% equ 0 (
    echo Found: Visual Studio 2019
    set CMAKE_GENERATOR="Visual Studio 16 2019"
)
where cl.exe 2>&1 | findstr /C:"19.3" >nul
if %ERRORLEVEL% equ 0 (
    echo Found: Visual Studio 2019
    set CMAKE_GENERATOR="Visual Studio 16 2019"
)
where cl.exe 2>&1 | findstr /C:"19.4" >nul
if %ERRORLEVEL% equ 0 (
    echo Found: Visual Studio 2019
    set CMAKE_GENERATOR="Visual Studio 16 2019"
)
where cl.exe 2>&1 | findstr /C:"19.10" >nul
if %ERRORLEVEL% equ 0 (
    echo Found: Visual Studio 2019
    set CMAKE_GENERATOR="Visual Studio 16 2019"
)
where cl.exe 2>&1 | findstr /C:"19.20" >nul
if %ERRORLEVEL% equ 0 (
    echo Found: Visual Studio 2019
    set CMAKE_GENERATOR="Visual Studio 16 2019"
)
where cl.exe 2>&1 | findstr /C:"19.30" >nul
if %ERRORLEVEL% equ 0 (
    echo Found: Visual Studio 2019
    set CMAKE_GENERATOR="Visual Studio 16 2019"
)
where cl.exe 2>&1 | findstr /C:"19.40" >nul
if %ERRORLEVEL% equ 0 (
    echo Found: Visual Studio 2019
    set CMAKE_GENERATOR="Visual Studio 16 2019"
)

if not defined CMAKE_GENERATOR (
    where cl.exe 2>&1 | findstr /C:"19.5" >nul
    if %ERRORLEVEL% equ 0 (
        echo Found: Visual Studio 2022
        set CMAKE_GENERATOR="Visual Studio 17 2022"
    )
    where cl.exe 2>&1 | findstr /C:"19.6" >nul
    if %ERRORLEVEL% equ 0 (
        echo Found: Visual Studio 2022
        set CMAKE_GENERATOR="Visual Studio 17 2022"
    )
    where cl.exe 2>&1 | findstr /C:"19.7" >nul
    if %ERRORLEVEL% equ 0 (
        echo Found: Visual Studio 2022
        set CMAKE_GENERATOR="Visual Studio 17 2022"
    )
    where cl.exe 2>&1 | findstr /C:"19.8" >nul
    if %ERRORLEVEL% equ 0 (
        echo Found: Visual Studio 2022
        set CMAKE_GENERATOR="Visual Studio 17 2022"
    )
    where cl.exe 2>&1 | findstr /C:"19.9" >nul
    if %ERRORLEVEL% equ 0 (
        echo Found: Visual Studio 2022
        set CMAKE_GENERATOR="Visual Studio 17 2022"
    )
    where cl.exe 2>&1 | findstr /C:"19.10" >nul
    if %ERRORLEVEL% equ 0 (
        echo Found: Visual Studio 2022
        set CMAKE_GENERATOR="Visual Studio 17 2022"
    )
)

if not defined CMAKE_GENERATOR (
    where cl.exe 2>&1 | findstr /C:"19.50" >nul
    if %ERRORLEVEL% equ 0 (
        echo Found: Visual Studio 2026
        set CMAKE_GENERATOR="Visual Studio 18 2026"
    )
)

if not defined CMAKE_GENERATOR (
    echo [WARNING] Could not detect exact VS version
    echo Using Visual Studio 18 2026 generator...
    set CMAKE_GENERATOR="Visual Studio 18 2026"
)

echo.
echo Configuration:
echo   Generator: %CMAKE_GENERATOR%
echo   Architecture: x64
echo   Qt Path: %QT_PATH%
echo.
echo Running CMake...
echo ========================================
echo.

cmake -G %CMAKE_GENERATOR% -A x64 ^
    -DCMAKE_PREFIX_PATH=%QT_PATH% ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_CXX_STANDARD=20 ^
    -DCMAKE_CXX_STANDARD_REQUIRED=ON ^
    ..

if %ERRORLEVEL% neq 0 (
    echo.
    echo ========================================
    echo [ERROR] CMake configuration failed!
    echo ========================================
    echo.
    echo Common issues:
    echo   1. Qt version mismatch (mingw_64 Qt with MSVC compiler)
    echo   2. Missing Qt MSVC libraries
    echo   3. CMake version too old
    echo.
    echo Solutions:
    echo   1. Use MSVC Qt version: E:\Qt\6.10.1\msvc2019_64
    echo   2. Reinstall Qt with MSVC compiler selected
    echo   3. Update CMake to version 3.20+
    echo.
    pause
    exit /b 1
)

echo.
echo ========================================
echo [SUCCESS] Visual Studio Solution Generated!
echo ========================================
echo.
echo Solution file: build\SimpleLogView.sln
echo.
echo You can now:
echo   1. Open build\SimpleLogView.sln in Visual Studio
echo   2. Build solution (F7 or Ctrl+Shift+B)
echo   3. Run application (F5)
echo.
echo Or build from command line:
echo   cmake --build . --config Release
echo.
pause
