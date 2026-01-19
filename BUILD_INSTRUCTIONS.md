# SimpleLogView Build Instructions

## Prerequisites

- **C++20 Compiler**: MinGW 64-bit (GCC 10+) or MSVC 2019+
- **CMake**: Version 3.20 or higher
- **Qt**: Version 6.10.1 installed at `E:\Qt\6.10.1\mingw_64`
- **OS**: Windows 10 or later

**Important**: If you see "CMAKE_CXX_COMPILER not set" or "CMake was unable to find a build program" errors, you need to install a C++ compiler first. Run `check_compiler.bat` to verify your setup, or see [INSTALL_COMPILER.md](INSTALL_COMPILER.md) for installation instructions.

## Quick Build (Windows)

### Step 1: Install C++ Compiler (if needed)

**Check your setup first:**
```cmd
check_compiler.bat
```

This will verify if you have:
- ✓ CMake installed
- ✓ C++ compiler (GCC or MSVC)
- ✓ Make tool (mingw32-make, nmake, or ninja)
- ✓ Qt 6.10.1
- ✓ C++20 support

**If compiler is missing, install one:**

Option 1: Quick install with MSYS2 (recommended):
```cmd
install_msys2.bat
```

Option 2: Manual installation - see [INSTALL_COMPILER.md](INSTALL_COMPILER.md) for:
- MSYS2 with MinGW-w64 (detailed guide)
- Standalone MinGW-w64 from winlibs.com
- Visual Studio Build Tools (MSVC)

### Step 2: Build the Project

### Using Batch Script

1. Double-click `build.bat` in the project root
2. Wait for build to complete
3. Executable will be at `build/bin/SimpleLogView.exe`

### Using PowerShell

1. Open PowerShell in the project directory
2. Run: `.\build.ps1`
3. If you see execution policy error, run:
   ```powershell
   Set-ExecutionPolicy -ExecutionPolicy RemoteSigned -Scope CurrentUser
   ```
4. Executable will be at `build/bin/SimpleLogView.exe`

### Step 3: Manual Build (Advanced)

#### Set Qt Environment (optional)

Run the environment setup script:
```cmd
set_qt_env.bat
```

Or manually set environment variables:
```cmd
set PATH=E:\Qt\6.10.1\mingw_64\bin;%PATH%
set CMAKE_PREFIX_PATH=E:\Qt\6.10.1\mingw_64
set Qt_DIR=E:\Qt\6.10.1\mingw_64\lib\cmake\Qt6
```

#### Configure CMake

```cmd
mkdir build
cd build
cmake -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release ..
```

#### Build

```cmd
cmake --build . --config Release -- -j%NUMBER_OF_PROCESSORS%
```

#### Run

```cmd
bin\SimpleLogView.exe
```

## Build Types

### Release Build (Default)
```cmd
cmake -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release ..
```
Optimized for performance, smaller executable.

### Debug Build
```cmd
cmake -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug ..
```
Includes debug symbols, larger executable, slower execution.

## Common Issues

### CMake cannot find Qt

**Error**: `Could not find Qt6Config.cmake`

**Solution**:
```cmd
# Set Qt path explicitly
cmake -DCMAKE_PREFIX_PATH=E:\Qt\6.10.1\mingw_64 -G "MinGW Makefiles" ..
```

### Missing MinGW compiler

**Error**: `The C compiler identification is unknown`

**Solution**:
Ensure MinGW is in your PATH:
```cmd
set PATH=E:\Qt\6.10.1\mingw_64\tools\mingw810_64\bin;%PATH%
```

### Build fails with linker errors

**Error**: `undefined reference to...`

**Solution**:
1. Clean build directory
2. Rebuild:
```cmd
cd build
cmake --build . --config Release --clean-first
```

## Qt Installation Verification

Verify your Qt installation:
```cmd
E:\Qt\6.10.1\mingw_64\bin\qmake --version
```

Expected output:
```
QMake version 3.1+
Using Qt version 6.10.1 in E:\Qt\6.10.1\mingw_64\lib
```

## Project Structure After Build

```
SimpleLogView/
├── build/              # Build output directory
│   ├── bin/           # Executable
│   │   └── SimpleLogView.exe
│   ├── CMakeFiles/   # CMake internal files
│   └── Makefile      # Generated makefiles
├── src/              # Source code
├── CMakeLists.txt    # CMake configuration
└── build.bat         # Build script
```

## IDE Setup

### Qt Creator

1. Open Qt Creator
2. File → Open File or Project
3. Select `CMakeLists.txt`
4. Configure build directory (e.g., `build`)
5. Click "Configure Project"
6. Qt Creator will automatically detect Qt from environment

### Visual Studio Code

1. Install C/C++ and CMake extensions
2. Set environment variables in `.vscode/settings.json`:
```json
{
    "cmake.configureArgs": [
        "-DCMAKE_PREFIX_PATH=E:\\Qt\\6.10.1\\mingw_64"
    ],
    "cmake.buildDirectory": "${workspaceFolder}/build"
}
```

3. Open CMakeLists.txt
4. Click "Configure All Projects"
5. Click "Build" button

## Performance Requirements

The build system is configured to meet these performance targets:
- 5MB file load: ≤ 3 seconds
- Filter response: ≤ 500ms
- UI response: ≤ 100ms
- Memory usage: ≤ 1.5x file size
- Maximum file size: 70MB

## Support

For issues or questions:
- Check [README.md](README.md) for project documentation
- Check [technical-specification.md](technical-specification.md) for architecture details
- Check [specs/](specs/) for feature specifications
