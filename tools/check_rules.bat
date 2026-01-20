@echo off
REM 复利工程规则检查工具 - Windows 启动脚本

setlocal enabledelayedexpansion

:: 设置颜色
set "GREEN=[92m"
set "RED=[91m"
set "YELLOW=[93m"
set "BLUE=[94m"
set "RESET=[0m"

echo.
echo %BLUE%============================================================%RESET%
echo %BLUE%复利工程规则检查工具%RESET%
echo %BLUE%============================================================%RESET%
echo.

:: 检查 Python 是否安装
python --version >nul 2>&1
if errorlevel 1 (
    echo %RED%错误: 未找到 Python，请先安装 Python 3.6 或更高版本%RESET%
    echo.
    pause
    exit /b 1
)

:: 检查脚本是否存在
if not exist "%~dp0check_code_rules.py" (
    echo %RED%错误: 找不到 check_code_rules.py 脚本%RESET%
    echo.
    pause
    exit /b 1
)

:: 获取脚本所在目录的父目录作为项目根目录
set "PROJECT_ROOT=%~dp0.."

:: 转换为绝对路径
pushd %PROJECT_ROOT%
set "PROJECT_ROOT=%CD%"
popd

echo %BLUE%项目根目录: %PROJECT_ROOT%%RESET%
echo.

:: 运行 Python 脚本
python "%~dp0check_code_rules.py" "%PROJECT_ROOT%"

:: 保存退出码
set EXIT_CODE=%errorlevel%

echo.
echo %GREEN%============================================================%RESET%
if %EXIT_CODE% equ 0 (
    echo %GREEN%检查完成！%RESET%
) else (
    echo %RED%检查完成，发现问题（退出码: %EXIT_CODE%）%RESET%
)
echo %GREEN%============================================================%RESET%
echo.

pause
