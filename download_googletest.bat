@echo off
setlocal enabledelayedexpansion

echo ========================================
echo Downloading Google Test for SimpleLogView
echo ========================================
echo.

REM Check if git is available
where git >nul 2>&1
if !errorlevel! neq 0 (
    echo ERROR: Git not found in PATH
    echo Please install Git: https://git-scm.com/download/win
    pause
    exit /b 1
)

echo Git found.
git --version
echo.

REM Check if googletest directory already exists
if exist "googletest" (
    echo Google Test directory already exists.
    echo Removing old directory...
    rmdir /s /q googletest
    if !errorlevel! neq 0 (
        echo ERROR: Failed to remove existing googletest directory
        echo Please close any open files and try again
        pause
        exit /b 1
    )
)

echo Downloading Google Test from GitHub...
echo This may take a few minutes depending on your network speed...
echo.

git clone --depth=1 --branch=release-1.12.1 https://github.com/google/googletest.git

if !errorlevel! neq 0 (
    echo.
    echo ERROR: Failed to download Google Test
    echo Please check your network connection or try downloading manually from:
    echo https://github.com/google/googletest/archive/refs/tags/release-1.12.1.zip
    pause
    exit /b 1
)

echo.
echo SUCCESS: Google Test downloaded successfully!
echo Directory: googletest/
echo.
echo You can now run generate_vs_sln_update.bat to generate the Visual Studio solution.
pause
