# Build script for SimpleLogView on Windows using PowerShell
# Requires: Qt 6.10.1, CMake 3.20+, MinGW 64-bit

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "SimpleLogView Build Script (Windows)" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# Set Qt path
$QtPath = "E:\Qt\6.10.1\mingw_64"

# Verify Qt path exists
if (-not (Test-Path $QtPath)) {
    Write-Host "ERROR: Qt path not found: $QtPath" -ForegroundColor Red
    Write-Host "Please update QtPath variable in this script with your Qt installation path." -ForegroundColor Yellow
    exit 1
}

# Add Qt bin to PATH
$Env:PATH = "$QtPath\bin;$Env:PATH"

# Set CMAKE_PREFIX_PATH
$Env:CMAKE_PREFIX_PATH = $QtPath

Write-Host "Qt Path: $QtPath" -ForegroundColor Green
Write-Host "Qt Version: 6.10.1" -ForegroundColor Green
Write-Host "CMAKE_PREFIX_PATH: $Env:CMAKE_PREFIX_PATH" -ForegroundColor Green
Write-Host ""

# Create build directory
$BuildDir = "build"
if (-not (Test-Path $BuildDir)) {
    New-Item -ItemType Directory -Path $BuildDir | Out-Null
    Write-Host "Created build directory" -ForegroundColor Gray
}

Set-Location $BuildDir

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Configuring CMake..." -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
cmake -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release ..
if ($LASTEXITCODE -ne 0) {
    Write-Host "CMake configuration failed!" -ForegroundColor Red
    Set-Location ..
    exit 1
}

Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Building..." -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
$ProcessorCount = [System.Environment]::ProcessorCount
Write-Host "Using $ProcessorCount processor(s)" -ForegroundColor Gray
cmake --build . --config Release -- -j$ProcessorCount
if ($LASTEXITCODE -ne 0) {
    Write-Host "Build failed!" -ForegroundColor Red
    Set-Location ..
    exit 1
}

Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Build completed successfully!" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Executable location: bin\SimpleLogView.exe" -ForegroundColor Green
Write-Host ""

Set-Location ..
