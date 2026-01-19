@echo off
REM Check compiler and toolchain setup for SimpleLogView

echo ========================================
echo Compiler and Toolchain Check
echo ========================================
echo.

REM Check CMake
echo [1/4] Checking CMake...
where cmake.exe >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo [ERROR] CMake not found in PATH
    echo Please install CMake 3.20 or higher: https://cmake.org/download/
    goto :error
)
cmake --version | findstr "cmake version"
if %ERRORLEVEL% neq 0 (
    echo [ERROR] CMake not properly installed
    goto :error
)
echo [OK] CMake installed
echo.

REM Check C++ Compiler
echo [2/4] Checking C++ compiler...
where g++.exe >nul 2>&1
if %ERRORLEVEL% neq 0 (
    where cl.exe >nul 2>&1
    if %ERRORLEVEL% neq 0 (
        echo [ERROR] No C++ compiler found
        echo.
        echo Please install a C++ compiler:
        echo   Option 1: Install MSYS2 with MinGW-w64 (RECOMMENDED)
        echo            Download: https://www.msys2.org/
        echo            Install: pacman -S mingw-w64-ucrt-x86_64-gcc
        echo.
        echo   Option 2: Download standalone MinGW-w64
        echo            Download: https://winlibs.com/
        echo            Extract to: C:\mingw64
        echo.
        echo   Option 3: Install Visual Studio Build Tools
        echo            Download: https://visualstudio.microsoft.com/downloads/
        echo            Select: Desktop development with C++
        echo.
        goto :error
    )
    echo [OK] MSVC compiler found (cl.exe)
    cl.exe 2>&1 | findstr "Compiler"
) else (
    echo [OK] MinGW compiler found (g++.exe)
    g++.exe --version | findstr "gcc version"
)
echo.

REM Check Make tool
echo [3/4] Checking Make tool...
where mingw32-make.exe >nul 2>&1
if %ERRORLEVEL% neq 0 (
    where nmake.exe >nul 2>&1
    if %ERRORLEVEL% neq 0 (
        where ninja.exe >nul 2>&1
        if %ERRORLEVEL% neq 0 (
            echo [ERROR] No Make tool found
            echo MinGW-make, NMake, or Ninja is required
            goto :error
        )
        echo [OK] Ninja found (ninja.exe)
    ) else (
        echo [OK] NMake found (nmake.exe)
    )
) else (
    echo [OK] MinGW Make found (mingw32-make.exe)
    mingw32-make.exe --version | findstr "Make"
)
echo.

REM Check Qt installation
echo [4/4] Checking Qt 6.10.1...
set QT_PATH=E:\Qt\6.10.1\mingw_64
if not exist "%QT_PATH%" (
    echo [ERROR] Qt not found at %QT_PATH%
    echo Please update QT_PATH in CMakeLists.txt or build scripts
    goto :error
)
echo [OK] Qt directory exists
echo Qt Path: %QT_PATH%

REM Check Qt qmake
where qmake.exe >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo [WARNING] qmake not in PATH, adding Qt bin to PATH...
    set PATH=%QT_PATH%\bin;%PATH%
)
qmake.exe --version 2>&1 | findstr "Qt version"
if %ERRORLEVEL% neq 0 (
    echo [ERROR] qmake not working properly
    goto :error
)
echo.

REM Check Qt modules
echo Checking Qt modules...
if exist "%QT_PATH%\include\QtCore\qglobal.h" (
    echo [OK] QtCore module found
) else (
    echo [ERROR] QtCore module not found
    goto :error
)

if exist "%QT_PATH%\include\QtGui\qwindow.h" (
    echo [OK] QtGui module found
) else (
    echo [ERROR] QtGui module not found
    goto :error
)

if exist "%QT_PATH%\include\QtWidgets\qwidget.h" (
    echo [OK] QtWidgets module found
) else (
    echo [ERROR] QtWidgets module not found
    goto :error
)

if exist "%QT_PATH%\lib\cmake\Qt6" (
    echo [OK] Qt6 CMake config found
) else (
    echo [ERROR] Qt6 CMake config not found
    goto :error
)
echo.

REM Check C++20 support
echo Checking C++20 support...
where g++.exe >nul 2>&1
if %ERRORLEVEL% equ 0 (
    g++.exe -std=c++20 -E -x c++ - < nul >nul 2>&1
    if %ERRORLEVEL% equ 0 (
        echo [OK] C++20 support detected
    ) else (
        echo [ERROR] C++20 not supported by compiler
        echo Please update to GCC 10+ or MSVC 2019+
        goto :error
    )
)
echo.

REM Summary
echo ========================================
echo Toolchain Check Complete
echo ========================================
echo.
echo All components are properly installed!
echo You can now build the project:
echo   - Run build.bat
echo   - Run build.ps1
echo   - Or use CMake directly
echo.
goto :end

:error
echo.
echo ========================================
echo Toolchain Check Failed
echo ========================================
echo.
echo Please fix the errors above before building.
echo See INSTALL_COMPILER.md for detailed installation instructions.
echo.
pause
exit /b 1

:end
pause
