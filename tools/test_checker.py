#!/usr/bin/env python3
"""
测试代码规则检查器的基本功能
"""

import sys
from pathlib import Path

# 添加父目录到路径
sys.path.insert(0, str(Path(__file__).parent))

from check_code_rules import CodeRulesChecker


def test_basic_functionality():
    """测试基本功能"""
    print("测试代码规则检查器...")

    # 创建测试项目
    test_dir = Path("test_project")
    test_dir.mkdir(exist_ok=True)

    # 创建一个简单的 CMakeLists.txt
    cmake_content = """
cmake_minimum_required(VERSION 3.10)
project(TestProject)

set(CMAKE_CXX_STANDARD 17)

add_executable(test_project
    main.cpp
    src/utils.cpp
)
"""

    (test_dir / "CMakeLists.txt").write_text(cmake_content)

    # 创建 main.cpp（缺少头文件）
    main_content = """
#include <iostream>

int main() {
    std::vector<int> v;
    return 0;
}
"""
    (test_dir / "main.cpp").write_text(main_content)

    # 创建 utils.h
    utils_h_content = """
#ifndef UTILS_H
#define UTILS_H

void calculate();

#endif // UTILS_H
"""
    (test_dir / "utils.h").write_text(utils_h_content)

    # 创建 src/utils.cpp
    src_dir = test_dir / "src"
    src_dir.mkdir(exist_ok=True)
    utils_cpp_content = """
#include "utils.h"
#include <vector>

void calculate() {
    std::vector<double> results;
}
"""
    (src_dir / "utils.cpp").write_text(utils_cpp_content)

    # 运行检查
    checker = CodeRulesChecker(str(test_dir))
    results = checker.check_all()

    # 清理
    import shutil
    shutil.rmtree(test_dir)

    print("\n测试完成！")
    return 0


if __name__ == "__main__":
    sys.exit(test_basic_functionality())
