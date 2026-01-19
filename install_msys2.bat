@echo off
REM Quick installer for MSYS2 with MinGW-w64 (Windows)
REM This script helps you set up the build environment

echo ========================================
echo MSYS2 + MinGW-w64 Installer
echo ========================================
echo.
echo This script will help you install the required build tools.
echo Please follow the instructions carefully.
echo.
echo Press any key to continue...
pause >nul
echo.

REM Check if MSYS2 is already installed
echo Checking for existing MSYS2 installation...
if exist "C:\msys64" (
    echo [OK] MSYS2 already installed at C:\msys64
    echo.
    echo You can install the compiler by running:
    echo   1. Open "MSYS2 MSYS" terminal
    echo   2. Run: pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
    echo.
    goto :end
)

echo MSYS2 not found.
echo.
echo ========================================
echo Step 1: Download MSYS2
echo ========================================
echo.
echo Opening MSYS2 download page...
echo Please download the latest "msys2-x86_64-*.exe" installer
echo.
start https://www.msys2.org/
echo.
echo After downloading:
echo 1. Run the installer
echo 2. Install to default location: C:\msys64
echo 3. When prompted, select "Run MSYS2 now"
echo 4. Press any key when you have completed the installation...
pause >nul

REM Verify installation
echo.
echo Verifying MSYS2 installation...
if not exist "C:\msys64\usr\bin\bash.exe" (
    echo [ERROR] MSYS2 installation not found
    echo Please ensure you installed MSYS2 to C:\msys64
    pause
    exit /b 1
)

echo [OK] MSYS2 installed successfully
echo.

REM Create installation commands file
echo Creating installation commands...
echo You need to run these commands in MSYS2 terminal:
echo.
echo ========================================
echo Installation Commands
echo ========================================
echo.
echo Open "MSYS2 MSYS" terminal and run:
echo.
echo   # Update package database
echo   pacman -Syu
echo.
echo   # Install MinGW-w64 compiler
echo   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
echo.
echo   # Or for more stable version:
echo   pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja
echo.

REM Create a temporary file with the commands
set CMDS=%TEMP%\msys2_install_commands.txt
echo # Open "MSYS2 MSYS" terminal and run these commands: > %CMDS%
echo. >> %CMDS%
echo # Update package database >> %CMDS%
echo pacman -Syu >> %CMDS%
echo. >> %CMDS%
echo # Install MinGW-w64 compiler >> %CMDS%
echo pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja >> %CMDS%
echo. >> %CMDS%
echo # Alternative (more stable): >> %CMDS%
echo pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja >> %CMDS%

notepad %CMDS%

echo.
echo ========================================
echo Next Steps
echo ========================================
echo.
echo 1. Open "MSYS2 MSYS" terminal from Start Menu
echo 2. Copy and run the commands shown above (or in notepad)
echo 3. Wait for installation to complete
echo 4. Run check_compiler.bat to verify installation
echo 5. Run build.bat to build SimpleLogView
echo.
echo See INSTALL_COMPILER.md for more detailed instructions.
echo.

:end
pause
