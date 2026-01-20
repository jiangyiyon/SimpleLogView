#!/usr/bin/env python3
"""
Code Rules Checker - 复利工程规则自动化检查工具

检查项目代码是否符合"复利工程"原则：
1. 头文件扫描：确保所有引用的类型/函数都有对应的头文件
2. 文件清单确认：验证所有源文件列表
3. CMake 交叉验证：确保 CMakeLists.txt 中的文件真实存在
4. 成对检查：确保 .h 文件有对应的 .cpp 实现

使用方法：
    python tools/check_code_rules.py [项目根目录]
"""

import os
import re
import sys
from pathlib import Path
from typing import Dict, List, Set, Tuple, Optional
from collections import defaultdict
import json


class CodeRulesChecker:
    """复利工程规则检查器"""

    def __init__(self, project_root: str):
        self.project_root = Path(project_root).resolve()
        self.issues = []
        self.warnings = []

        # 标准库类型到头文件的映射
        self.stdlib_map = {
            # 容器
            'vector': '<vector>',
            'string': '<string>',
            'map': '<map>',
            'unordered_map': '<unordered_map>',
            'set': '<set>',
            'unordered_set': '<unordered_set>',
            'list': '<list>',
            'queue': '<queue>',
            'stack': '<stack>',
            'deque': '<deque>',
            'array': '<array>',
            'tuple': '<tuple>',
            'pair': '<utility>',
            'optional': '<optional>',
            'variant': '<variant>',
            'shared_ptr': '<memory>',
            'unique_ptr': '<memory>',
            'weak_ptr': '<memory>',
            # 算法
            'sort': '<algorithm>',
            'find': '<algorithm>',
            'transform': '<algorithm>',
            'for_each': '<algorithm>',
            # I/O
            'cout': '<iostream>',
            'cin': '<iostream>',
            'cerr': '<iostream>',
            'ifstream': '<fstream>',
            'ofstream': '<fstream>',
            'fstream': '<fstream>',
            'stringstream': '<sstream>',
            # 其他
            'mutex': '<mutex>',
            'thread': '<thread>',
            'chrono': '<chrono>',
            'regex': '<regex>',
            'function': '<functional>',
        }

        # Qt 类型到头文件的映射
        self.qt_map = {
            'QString': '<QString>',
            'QVector': '<QVector>',
            'QList': '<QList>',
            'QMap': '<QMap>',
            'QHash': '<QHash>',
            'QSet': '<QSet>',
            'QSharedPointer': '<QSharedPointer>',
            'QScopedPointer': '<QScopedPointer>',
            'QWeakPointer': '<QWeakPointer>',
            'QFile': '<QFile>',
            'QTextStream': '<QTextStream>',
            'QDateTime': '<QDateTime>',
            'QRegularExpression': '<QRegularExpression>',
            'QColor': '<QColor>',
            'QWidget': '<QWidget>',
            'QMainWindow': '<QMainWindow>',
            'QSettings': '<QSettings>',
            'QApplication': '<QApplication>',
            'QCoreApplication': '<QCoreApplication>',
        }

    def check_all(self) -> Dict:
        """执行所有规则检查"""
        print(f"\n{'='*60}")
        print(f"复利工程规则检查工具")
        print(f"项目根目录: {self.project_root}")
        print(f"{'='*60}\n")

        results = {
            'rule1': self.check_header_includes(),
            'rule2': self.check_file_listing(),
            'rule3': self.check_cmake_cross_validation(),
            'rule4': self.check_header_source_pairs()
        }

        self.print_summary(results)
        return results

    def check_header_includes(self) -> Dict:
        """规则1：头文件扫描检查"""
        print(f"\n{'─'*60}")
        print("规则1：头文件扫描检查")
        print(f"{'─'*60}")

        cpp_files = list(self.project_root.rglob("*.cpp"))
        issues = []

        for cpp_file in cpp_files:
            # 跳过测试文件和第三方文件
            if any(x in str(cpp_file) for x in ['build', 'third_party', 'external']):
                continue

            content = cpp_file.read_text(encoding='utf-8', errors='ignore')
            includes = self._extract_includes(content)
            used_types = self._extract_used_types(content)

            # 检查标准库类型
            for type_name in used_types['std']:
                if type_name in self.stdlib_map:
                    required_header = self.stdlib_map[type_name]
                    if not any(req in includes for req in [required_header, f'<{required_header[1:-1]}']):
                        issues.append({
                            'file': str(cpp_file.relative_to(self.project_root)),
                            'type': 'missing_std_header',
                            'message': f"缺少标准库头文件 {required_header} (用于类型: {type_name})",
                            'severity': 'error'
                        })

            # 检查 Qt 类型
            for type_name in used_types['qt']:
                if type_name in self.qt_map:
                    required_header = self.qt_map[type_name]
                    if not any(req in includes for req in [required_header, f'<{required_header[1:-1]}']):
                        issues.append({
                            'file': str(cpp_file.relative_to(self.project_root)),
                            'type': 'missing_qt_header',
                            'message': f"缺少 Qt 头文件 {required_header} (用于类型: {type_name})",
                            'severity': 'error'
                        })

            # 检查自定义类型
            for type_name in used_types['custom']:
                # 跳过模板类型
                if '<' in type_name or '>' in type_name:
                    continue

                expected_header = self._find_header_for_type(type_name, cpp_file.parent)
                if expected_header and not any(h.endswith(expected_header) or h.startswith(f'"{expected_header}') for h in includes):
                    issues.append({
                        'file': str(cpp_file.relative_to(self.project_root)),
                        'type': 'missing_custom_header',
                        'message': f"可能缺少头文件 {expected_header} (用于类型: {type_name})",
                        'severity': 'warning'
                    })

        # 输出结果
        if issues:
            print(f"❌ 发现 {len(issues)} 个头文件问题：\n")
            for issue in issues:
                severity_icon = "🔴" if issue['severity'] == 'error' else "🟡"
                print(f"  {severity_icon} {issue['file']}")
                print(f"     {issue['message']}\n")
        else:
            print("✅ 所有头文件依赖检查通过")

        return {'status': 'pass' if not issues else 'fail', 'issues': issues}

    def check_file_listing(self) -> Dict:
        """规则2：文件清单确认"""
        print(f"\n{'─'*60}")
        print("规则2：文件清单确认")
        print(f"{'─'*60}")

        issues = []
        cpp_files = list(self.project_root.rglob("*.cpp"))

        # 过滤掉构建目录
        cpp_files = [f for f in cpp_files if 'build' not in str(f)]

        print(f"\n发现的源文件数量: {len(cpp_files)}")

        # 按目录分组
        by_dir = defaultdict(list)
        for f in cpp_files:
            rel_path = f.relative_to(self.project_root)
            parent = str(rel_path.parent)
            by_dir[parent].append(rel_path.name)

        print("\n按目录分组:")
        for dir_name in sorted(by_dir.keys()):
            files = sorted(by_dir[dir_name])
            print(f"  {dir_name}/")
            for f in files:
                print(f"    - {f}")

        return {'status': 'pass', 'files': [str(f.relative_to(self.project_root)) for f in cpp_files]}

    def check_cmake_cross_validation(self) -> Dict:
        """规则3：CMake 交叉验证"""
        print(f"\n{'─'*60}")
        print("规则3：CMake 交叉验证")
        print(f"{'─'*60}")

        cmake_files = list(self.project_root.glob("CMakeLists.txt")) + \
                    list(self.project_root.rglob("CMakeLists.txt"))

        issues = []

        for cmake_file in cmake_files:
            if 'build' in str(cmake_file):
                continue

            content = cmake_file.read_text(encoding='utf-8')
            listed_files = self._extract_cmake_files(content)

            if not listed_files:
                continue

            print(f"\n检查文件: {cmake_file.relative_to(self.project_root)}")
            print(f"  CMake 中列出的文件数: {len(listed_files)}")

            missing_files = []
            for cmake_path in listed_files:
                # 将 CMake 路径转换为绝对路径
                cmake_abs_path = (cmake_file.parent / cmake_path).resolve()

                # 检查文件是否存在
                if not cmake_abs_path.exists():
                    # 尝试从项目根目录查找
                    abs_from_root = (self.project_root / cmake_path).resolve()
                    if not abs_from_root.exists():
                        missing_files.append({
                            'cmake_path': cmake_path,
                            'file': str(cmake_file.relative_to(self.project_root))
                        })

            if missing_files:
                print(f"\n❌ 发现 {len(missing_files)} 个缺失文件：")
                for mf in missing_files:
                    issues.append({
                        'file': mf['file'],
                        'type': 'missing_source_file',
                        'message': f"CMake 引用的文件不存在: {mf['cmake_path']}",
                        'severity': 'error'
                    })
                    print(f"  🔴 {mf['cmake_path']}")
            else:
                print("  ✅ 所有列出的文件都存在")

        return {'status': 'pass' if not issues else 'fail', 'issues': issues}

    def check_header_source_pairs(self) -> Dict:
        """规则4：成对检查"""
        print(f"\n{'─'*60}")
        print("规则4：头文件/源文件成对检查")
        print(f"{'─'*60}")

        issues = []
        header_files = list(self.project_root.rglob("*.h")) + \
                      list(self.project_root.rglob("*.hpp"))

        # 过滤掉构建目录
        header_files = [f for f in header_files if 'build' not in str(f)]

        print(f"\n发现的头文件数量: {len(header_files)}\n")

        for header_file in header_files:
            # 跳过测试头文件和第三方头文件
            if any(x in str(header_file) for x in ['test_', 'third_party', 'external']):
                continue

            content = header_file.read_text(encoding='utf-8', errors='ignore')

            # 检查是否有非内联函数声明
            function_declarations = self._extract_function_declarations(content)

            # 如果有函数声明，检查是否有对应的 .cpp 文件
            if function_declarations:
                expected_cpp = header_file.with_suffix('.cpp')
                rel_path = header_file.relative_to(self.project_root)

                if not expected_cpp.exists():
                    # 尝试在 src/ 或同一目录查找
                    alternatives = [
                        header_file.parent / f"{header_file.stem}.cpp",
                        self.project_root / "src" / f"{header_file.stem}.cpp"
                    ]

                    has_implementation = any(alt.exists() for alt in alternatives)

                    if not has_implementation:
                        # 检查是否是纯头文件（只有内联/模板函数）
                        is_pure_header = self._is_pure_header(content)

                        if not is_pure_header:
                            issues.append({
                                'file': str(rel_path),
                                'type': 'missing_implementation',
                                'message': f"头文件中有函数声明但找不到对应的 .cpp 文件",
                                'severity': 'warning'
                            })
                            print(f"🟡 {rel_path}")
                            print(f"   ⚠️  缺少对应的 .cpp 实现文件")
                            print(f"   声明的函数数: {len(function_declarations)}\n")

        if not issues:
            print("✅ 所有头文件/源文件配对检查通过")

        return {'status': 'pass' if not issues else 'fail', 'issues': issues}

    def _extract_includes(self, content: str) -> List[str]:
        """提取 #include 语句"""
        pattern = r'#include\s+[<"]([^>"]+)[>"]'
        return re.findall(pattern, content)

    def _extract_used_types(self, content: str) -> Dict[str, Set[str]]:
        """提取使用的类型"""
        used = {
            'std': set(),
            'qt': set(),
            'custom': set()
        }

        # 匹配标准库类型
        std_pattern = r'\b(std::(?:vector|string|map|unordered_map|set|unordered_set|list|queue|stack|deque|array|tuple|pair|optional|variant|shared_ptr|unique_ptr|weak_ptr|sort|find|transform|for_each|cout|cin|cerr|ifstream|ofstream|fstream|stringstream|mutex|thread|chrono|regex|function))\b'
        std_matches = re.findall(std_pattern, content)
        for match in std_matches:
            used['std'].add(match.replace('std::', ''))

        # 匹配 Qt 类型
        qt_pattern = r'\b(Q(?:String|Vector|List|Map|Hash|Set|SharedPointer|ScopedPointer|WeakPointer|File|TextStream|DateTime|RegularExpression|Color|Widget|MainWindow|Settings|Application|CoreApplication))\b'
        qt_matches = re.findall(qt_pattern, content)
        used['qt'].update(qt_matches)

        # 匹配自定义类型（大写开头的类名）
        custom_pattern = r'\b([A-Z][a-zA-Z0-9_]*)\b'
        custom_matches = re.findall(custom_pattern, content)

        # 过滤掉已知的标准库和 Qt 类型
        known_types = set(self.stdlib_map.keys()) | set(self.qt_map.keys())
        for match in custom_matches:
            if match not in known_types and len(match) > 2:  # 至少3个字符
                used['custom'].add(match)

        return used

    def _find_header_for_type(self, type_name: str, search_dir: Path) -> Optional[str]:
        """为自定义类型查找头文件"""
        # 搜索可能的头文件
        possible_headers = [
            f"{type_name.lower()}.h",
            f"{type_name}.h",
            f"{type_name.lower()}.hpp",
            f"{type_name}.hpp"
        ]

        # 在当前目录和 src/ 中查找
        search_dirs = [search_dir, self.project_root / "src"]

        for dir_path in search_dirs:
            for header in possible_headers:
                if (dir_path / header).exists():
                    return header

        return None

    def _extract_cmake_files(self, content: str) -> List[str]:
        """从 CMakeLists.txt 中提取文件列表"""
        files = []

        # 匹配 add_executable 或 add_library 中的文件
        pattern = r'(?:add_executable|add_library)\s*\([^)]+\)'
        matches = re.findall(pattern, content, re.MULTILINE | re.DOTALL)

        for match in matches:
            # 提取文件名（去除注释）
            lines = match.split('\n')
            for line in lines:
                line = line.strip()
                # 跳过注释
                if line.startswith('#') or ')' in line:
                    continue
                # 提取 .cpp 文件
                if '.cpp' in line:
                    file_path = line.split()[0]
                    files.append(file_path)

        return files

    def _extract_function_declarations(self, content: str) -> List[str]:
        """提取函数声明"""
        # 匹配函数声明（简化版）
        patterns = [
            r'^\s*\w+\s+\w+\s*\([^)]*\)\s*[;,]',  # 返回类型 函数名(参数)
            r'^\s*virtual\s+\w+\s+\w+\s*\([^)]*\)\s*[;,]',  # 虚函数
            r'^\s*static\s+\w+\s+\w+\s*\([^)]*\)\s*[;,]',  # 静态函数
        ]

        declarations = []
        for pattern in patterns:
            matches = re.findall(pattern, content, re.MULTILINE)
            declarations.extend(matches)

        return declarations

    def _is_pure_header(self, content: str) -> bool:
        """检查是否是纯头文件（只有内联或模板函数）"""
        # 如果有内联函数或模板函数，可能是纯头文件
        inline_count = content.count('inline')
        template_count = content.count('template')

        # 如果大部分函数都是内联或模板，认为是纯头文件
        total_functions = len(self._extract_function_declarations(content))
        if total_functions == 0:
            return True

        pure_functions = inline_count + template_count
        return pure_functions >= total_functions * 0.8

    def print_summary(self, results: Dict):
        """打印汇总报告"""
        print(f"\n{'='*60}")
        print("检查结果汇总")
        print(f"{'='*60}\n")

        total_issues = 0
        total_errors = 0
        total_warnings = 0

        for rule_name, result in results.items():
            status_icon = "✅" if result['status'] == 'pass' else "❌"
            print(f"{status_icon} {rule_name}: {result['status'].upper()}")

            if 'issues' in result:
                for issue in result['issues']:
                    total_issues += 1
                    if issue['severity'] == 'error':
                        total_errors += 1
                    else:
                        total_warnings += 1

        print(f"\n{'─'*60}")
        print(f"总计: {total_issues} 个问题")
        print(f"  错误: {total_errors}")
        print(f"  警告: {total_warnings}")
        print(f"{'='*60}\n")

        if total_errors > 0:
            print("⚠️  发现错误，请修复后再编译项目！")
            return 1
        elif total_warnings > 0:
            print("⚠️  发现警告，建议修复以确保代码质量。")
            return 0
        else:
            print("✅ 所有规则检查通过！代码符合复利工程原则。")
            return 0


def main():
    """主函数"""
    if len(sys.argv) > 1:
        project_root = sys.argv[1]
    else:
        # 默认使用脚本所在目录的父目录
        script_dir = Path(__file__).parent
        project_root = script_dir.parent

    checker = CodeRulesChecker(str(project_root))
    results = checker.check_all()

    # 生成 JSON 报告
    report_file = project_root / "build" / "code_rules_report.json"
    report_file.parent.mkdir(parents=True, exist_ok=True)

    with open(report_file, 'w', encoding='utf-8') as f:
        json.dump(results, f, indent=2, ensure_ascii=False)

    print(f"\n详细报告已保存到: {report_file}")

    # 返回退出码
    total_errors = sum(
        sum(1 for i in r.get('issues', []) if i['severity'] == 'error')
        for r in results.values()
    )

    sys.exit(0 if total_errors == 0 else 1)


if __name__ == "__main__":
    main()
