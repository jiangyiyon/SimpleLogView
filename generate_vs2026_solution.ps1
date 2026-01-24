# 由于这是一个PowerShell脚本，请使用.ps1扩展名
# PowerShell脚本版本的VS 2026解决方案生成器

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "SimpleLogView - Visual Studio 2026 Solution Generator" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# 设置默认值
$QT_VERSION = "6.10.1"
$VS_YEAR = "2026"
$GENERATOR_NAME = "Visual Studio 19 2026"
$ARCHITECTURE = "x64"
$BUILD_TYPE = "Release"

# 检查是否已安装Visual Studio 2026
Write-Host "Checking for Visual Studio $VS_YEAR installation..." -ForegroundColor Yellow

# 尝试查找Visual Studio安装
$vsInstalled = $false
$vsVersions = @(
    @{ Year = "2026"; RegKey = "HKLM:\SOFTWARE\Microsoft\VisualStudio\19.0\Setup\VC"; Generator = "Visual Studio 19 2026" },
    @{ Year = "2024"; RegKey = "HKLM:\SOFTWARE\Microsoft\VisualStudio\18.0\Setup\VC"; Generator = "Visual Studio 18 2024" },
    @{ Year = "2024"; RegKey = "HKLM:\SOFTWARE\WOW6432Node\Microsoft\VisualStudio\18.0\Setup\VC"; Generator = "Visual Studio 18 2024" },
    @{ Year = "2022"; RegKey = "HKLM:\SOFTWARE\Microsoft\VisualStudio\17.0\Setup\VC"; Generator = "Visual Studio 17 2022" },
    @{ Year = "2019"; RegKey = "HKLM:\SOFTWARE\WOW6432Node\Microsoft\VisualStudio\16.0\Setup\VC"; Generator = "Visual Studio 16 2019" }
)

foreach ($vsVer in $vsVersions) {
    if (Test-Path $vsVer.RegKey) {
        Write-Host "Found Visual Studio $($vsVer.Year) installation" -ForegroundColor Green
        $VS_YEAR = $vsVer.Year
        $GENERATOR_NAME = $vsVer.Generator
        $vsInstalled = $true
        break
    }
}

if (-not $vsInstalled) {
    Write-Host "ERROR: No supported Visual Studio version found (VS 2019, 2022, 2024, or 2026)" -ForegroundColor Red
    Write-Host "Please install Visual Studio $VS_YEAR or a supported earlier version." -ForegroundColor Red
    Pause
    exit 1
}

Write-Host ""
Write-Host "Checking for Qt $QT_VERSION installation..." -ForegroundColor Yellow

# 检查Qt环境变量
$QT_PATH = ""
if ($env:QTDIR) {
    Write-Host "Using QTDIR environment variable: $env:QTDIR" -ForegroundColor Green
    $QT_PATH = $env:QTDIR
}
elseif ($env:CMAKE_PREFIX_PATH) {
    Write-Host "Using CMAKE_PREFIX_PATH environment variable: $env:CMAKE_PREFIX_PATH" -ForegroundColor Green
    $QT_PATH = $env:CMAKE_PREFIX_PATH
}
else {
    # 尝试常见安装位置
    $qtPaths = @(
        "C:\Qt\$QT_VERSION\msvc2022_64",
        "C:\Qt\$QT_VERSION\msvc2019_64",
        "E:\Qt\$QT_VERSION\msvc2022_64",
        "E:\Qt\$QT_VERSION\msvc2019_64"
    )
    
    foreach ($path in $qtPaths) {
        if (Test-Path $path) {
            $QT_PATH = $path
            Write-Host "Found Qt at: $path" -ForegroundColor Green
            break
        }
    }
    
    if (-not $QT_PATH) {
        Write-Host "ERROR: Qt $QT_VERSION not found in common locations." -ForegroundColor Red
        Write-Host "Please install Qt $QT_VERSION with MSVC compiler support." -ForegroundColor Red
        Write-Host "Make sure to select the MSVC version that matches your Visual Studio version." -ForegroundColor Red
        Pause
        exit 1
    }
}

# 验证Qt路径是否存在且包含必要的文件
if (-not (Test-Path "$QT_PATH\lib\cmake\Qt6")) {
    Write-Host "ERROR: Qt installation appears incomplete or invalid at: $QT_PATH" -ForegroundColor Red
    Write-Host "Expected to find lib\cmake\Qt6 directory." -ForegroundColor Red
    Pause
    exit 1
}

Write-Host ""
Write-Host "Checking for CMake..." -ForegroundColor Yellow

try {
    $cmakeVersion = cmake --version
    Write-Host "CMake found." -ForegroundColor Green
    Write-Host $cmakeVersion
}
catch {
    Write-Host "ERROR: CMake not found in PATH" -ForegroundColor Red
    Write-Host "Please install CMake (version 3.20 or higher) and ensure it's in your PATH." -ForegroundColor Red
    Pause
    exit 1
}

# 创建构建目录
Write-Host ""
Write-Host "Creating build directory..." -ForegroundColor Yellow

if (!(Test-Path "build")) {
    New-Item -ItemType Directory -Name "build" | Out-Null
}
Set-Location build

# 使用CMake生成Visual Studio解决方案
Write-Host ""
Write-Host "Generating Visual Studio solution with CMake..." -ForegroundColor Yellow
Write-Host "Generator: $GENERATOR_NAME" -ForegroundColor Yellow
Write-Host "Architecture: $ARCHITECTURE" -ForegroundColor Yellow
Write-Host "Qt Path: $QT_PATH" -ForegroundColor Yellow

$cmakeArgs = @(
    "-G", "`"$GENERATOR_NAME`"",
    "-A", $ARCHITECTURE,
    "-DCMAKE_PREFIX_PATH=`"$QT_PATH`"",
    "-DCMAKE_BUILD_TYPE=$BUILD_TYPE",
    "-DCMAKE_CXX_STANDARD=20",
    "-DCMAKE_CXX_STANDARD_REQUIRED=ON",
    ".."
)

$cmakeCmd = "cmake " + ($cmakeArgs -join " ")

try {
    Invoke-Expression $cmakeCmd
    
    if ($LASTEXITCODE -ne 0) {
        Write-Host ""
        Write-Host "ERROR: CMake generation failed." -ForegroundColor Red
        Write-Host "Please check the above error messages for details." -ForegroundColor Red
        Set-Location ..
        Pause
        exit 1
    }
}
catch {
    Write-Host "Error occurred during CMake execution: $_" -ForegroundColor Red
    Set-Location ..
    Pause
    exit 1
}

Write-Host ""
Write-Host "SUCCESS: Visual Studio solution generated successfully!" -ForegroundColor Green
Write-Host ""
Write-Host "Generated files are located in the 'build' directory:" -ForegroundColor Green
Write-Host "- SimpleLogView.sln (Visual Studio solution)" -ForegroundColor Green
Write-Host "- SimpleLogView.vcxproj (Main project file)" -ForegroundColor Green
Write-Host ""
Write-Host "To build:" -ForegroundColor Green
Write-Host "1. Open build\SimpleLogView.sln in Visual Studio $VS_YEAR" -ForegroundColor Green
Write-Host "2. Select Configuration (Debug or Release) and Architecture (x64)" -ForegroundColor Green
Write-Host "3. Build > Build Solution or press Ctrl+Shift+B" -ForegroundColor Green
Write-Host ""
Write-Host "Or build from command line:" -ForegroundColor Green
Write-Host "cd build" -ForegroundColor Green
Write-Host "cmake --build . --config $BUILD_TYPE" -ForegroundColor Green
Write-Host ""

# 检查解决方案文件
if (Test-Path "SimpleLogView.sln") {
    Write-Host "Solution file found: SimpleLogView.sln" -ForegroundColor Green
}
else {
    Write-Host "WARNING: Solution file not found in expected location" -ForegroundColor Yellow
}

Set-Location ..
Write-Host ""
Write-Host "Press Enter to exit..."
Read-Host