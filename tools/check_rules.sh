#!/bin/bash
# 复利工程规则检查工具 - Linux/macOS 启动脚本

# 设置颜色
GREEN='\033[92m'
RED='\033[91m'
YELLOW='\033[93m'
BLUE='\033[94m'
RESET='\033[0m'

echo ""
echo "${BLUE}============================================================${RESET}"
echo "${BLUE}复利工程规则检查工具${RESET}"
echo "${BLUE}============================================================${RESET}"
echo ""

# 检查 Python 是否安装
if ! command -v python3 &> /dev/null; then
    echo "${RED}错误: 未找到 python3，请先安装 Python 3.6 或更高版本${RESET}"
    echo ""
    exit 1
fi

# 获取脚本所在目录
SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"

# 检查脚本是否存在
if [ ! -f "$SCRIPT_DIR/check_code_rules.py" ]; then
    echo "${RED}错误: 找不到 check_code_rules.py 脚本${RESET}"
    echo ""
    exit 1
fi

# 获取项目根目录（脚本目录的父目录）
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
PROJECT_ROOT="$(cd "$PROJECT_ROOT" && pwd)"

echo "${BLUE}项目根目录: ${PROJECT_ROOT}${RESET}"
echo ""

# 运行 Python 脚本
python3 "$SCRIPT_DIR/check_code_rules.py" "$PROJECT_ROOT"
EXIT_CODE=$?

echo ""
echo "${GREEN}============================================================${RESET}"
if [ $EXIT_CODE -eq 0 ]; then
    echo "${GREEN}检查完成！${RESET}"
else
    echo "${RED}检查完成，发现问题（退出码: $EXIT_CODE）${RESET}"
fi
echo "${GREEN}============================================================${RESET}"
echo ""

exit $EXIT_CODE
