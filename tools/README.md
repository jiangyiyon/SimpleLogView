# 复利工程规则检查工具

这是一个自动化检查工具，用于验证项目代码是否符合"复利工程"原则。

## 功能

该工具检查以下四个核心规则：

### 规则1：头文件扫描
✅ 检查每个 `.cpp` 文件中调用的所有函数、使用的所有类
✅ 确保标准库类型（如 `std::vector`）有对应的 `#include <vector>`
✅ 确保 Qt 类型（如 `QString`）有对应的 `#include <QString>`
✅ 检查自定义类型是否有对应的头文件

### 规则2：文件清单确认
✅ 列出项目中所有的 `.cpp` 源文件
✅ 按目录分组显示
✅ 用于与 CMakeLists.txt 交叉验证

### 规则3：CMake 交叉验证
✅ 检查 `CMakeLists.txt` 中列出的每个文件是否真实存在
✅ 验证文件路径是否正确
✅ 确保没有"假设存在"的文件

### 规则4：成对检查
✅ 检查每个包含函数声明的 `.h` 文件
✅ 确保有对应的 `.cpp` 实现文件
✅ 识别纯头文件（模板、内联函数）并跳过检查

## 使用方法

### Windows

#### 方法1：直接运行批处理脚本
```cmd
tools\check_rules.bat
```

#### 方法2：使用 PowerShell
```powershell
python tools\check_code_rules.py
```

#### 方法3：指定项目目录
```cmd
python tools\check_code_rules.py E:\path\to\project
```

### Linux / macOS

```bash
# 添加执行权限
chmod +x tools/check_code_rules.py

# 运行检查
./tools/check_code_rules.py

# 或指定目录
./tools/check_code_rules.py /path/to/project
```

## 输出示例

```
============================================================
复利工程规则检查工具
项目根目录: E:\SimpleLogview\SimpleLogView
============================================================

------------------------------------------------------------
规则1：头文件扫描检查
------------------------------------------------------------
🔴 src/main.cpp
     缺少标准库头文件 <vector> (用于类型: vector)

❌ 发现 1 个头文件问题：

------------------------------------------------------------
规则2：文件清单确认
------------------------------------------------------------
发现的源文件数量: 15

按目录分组:
  src/
    - main.cpp
    - models/LogEntry.cpp
    - utils/LogParser.cpp

------------------------------------------------------------
规则3：CMake 交叉验证
------------------------------------------------------------

检查文件: CMakeLists.txt
  CMake 中列出的文件数: 15
  ✅ 所有列出的文件都存在

------------------------------------------------------------
规则4：头文件/源文件成对检查
------------------------------------------------------------
发现的头文件数量: 10

✅ 所有头文件/源文件配对检查通过

============================================================
检查结果汇总
============================================================

✅ rule1: FAIL
✅ rule2: PASS
✅ rule3: PASS
✅ rule4: PASS

------------------------------------------------------------
总计: 1 个问题
  错误: 1
  警告: 0
============================================================

⚠️  发现错误，请修复后再编译项目！
```

## 报告文件

检查完成后，工具会生成详细的 JSON 格式报告：

```
build/code_rules_report.json
```

该报告包含：
- 每个规则的检查状态
- 发现的所有问题（类型、文件路径、消息、严重级别）
- 可以用于 CI/CD 集成

## 集成到 CI/CD

### GitHub Actions

```yaml
name: Code Rules Check

on: [push, pull_request]

jobs:
  check:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v2
      - name: Set up Python
        uses: actions/setup-python@v2
        with:
          python-version: '3.8'
      - name: Check code rules
        run: |
          python tools/check_code_rules.py
```

### CMake 预构建检查

在 `CMakeLists.txt` 中添加检查步骤：

```cmake
# 在 project() 之后添加
find_program(PYTHON_EXECUTABLE python)

if(PYTHON_EXECUTABLE)
    add_custom_target(check_code_rules
        COMMAND ${PYTHON_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/check_code_rules.py
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Checking code rules..."
    )
endif()
```

然后运行：
```bash
cmake --build . --target check_code_rules
```

## 规则说明

### 为什么需要这些检查？

1. **头文件扫描**：防止因缺少头文件导致的编译错误
2. **文件清单确认**：确保所有源文件都被构建系统识别
3. **CMake 交叉验证**：防止引用不存在的文件（链接错误）
4. **成对检查**：确保声明的函数都有实现（链接错误）

### 错误级别

- 🔴 **错误**：必须修复，否则无法编译
- 🟡 **警告**：建议修复，以提高代码质量

### 特殊情况处理

工具会自动跳过以下情况：
- 构建目录（`build/`）中的文件
- 测试文件（`test_*.cpp`）
- 第三方库文件（`third_party/`, `external/`）
- 纯头文件（模板类、内联函数）

## 自定义配置

### 添加新的标准库映射

编辑 `check_code_rules.py` 中的 `stdlib_map`：

```python
self.stdlib_map = {
    'mytype': '<myheader>',
    # ... 添加更多映射
}
```

### 添加新的 Qt 类型映射

编辑 `check_code_rules.py` 中的 `qt_map`：

```python
self.qt_map = {
    'QMyType': '<QMyType>',
    # ... 添加更多映射
}
```

## 贡献

如果发现问题或有改进建议，请：
1. 提交 Issue 描述问题
2. 提交 Pull Request 修复问题

## 许可证

与主项目保持一致。
