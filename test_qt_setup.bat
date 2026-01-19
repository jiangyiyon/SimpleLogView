@echo off
REM Test script to verify Qt 6.10.1 setup

echo ========================================
echo Qt 6.10.1 Setup Verification
echo ========================================
echo.

REM Set Qt path
set QT_PATH=E:\Qt\6.10.1\mingw_64

echo Checking Qt installation...
if not exist "%QT_PATH%" (
    echo [ERROR] Qt path not found: %QT_PATH%
    echo Please update QT_PATH in this script with your Qt installation path.
    pause
    exit /b 1
)

echo [OK] Qt directory exists
echo.

echo Checking Qt components...
if exist "%QT_PATH%\bin\qmake.exe" (
    echo [OK] qmake.exe found
    "%QT_PATH%\bin\qmake.exe" --version
) else (
    echo [ERROR] qmake.exe not found
)

if exist "%QT_PATH%\bin\cmake.exe" (
    echo [OK] cmake.exe found
    "%QT_PATH%\bin\cmake.exe" --version
) else (
    echo [WARNING] cmake.exe not found in Qt bin (system cmake will be used)
)

if exist "%QT_PATH%\bin\g++.exe" (
    echo [OK] g++.exe (MinGW compiler) found
    "%QT_PATH%\bin\g++.exe" --version | findstr /C:"gcc version"
) else (
    echo [ERROR] g++.exe not found
    echo MinGW compiler is required for building
)

echo.
echo Checking Qt 6 modules...
if exist "%QT_PATH%\include\QtCore\qglobal.h" (
    echo [OK] QtCore module found
) else (
    echo [ERROR] QtCore module not found
)

if exist "%QT_PATH%\include\QtGui\qwindow.h" (
    echo [OK] QtGui module found
) else (
    echo [ERROR] QtGui module not found
)

if exist "%QT_PATH%\include\QtWidgets\qwidget.h" (
    echo [OK] QtWidgets module found
) else (
    echo [ERROR] QtWidgets module not found
)

if exist "%QT_PATH%\lib\cmake\Qt6" (
    echo [OK] Qt6 CMake configuration found
) else (
    echo [ERROR] Qt6 CMake configuration not found
)

echo.
echo ========================================
echo Qt 6.10.1 Setup Verification Complete
echo ========================================
echo.
echo If all checks passed, you can now build the project:
echo   - Run build.bat (quick build)
echo   - Run build.ps1 (PowerShell build)
echo   - See BUILD_INSTRUCTIONS.md for detailed instructions
echo.
pause
