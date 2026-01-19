# SimpleLogView

A high-performance log viewer desktop application built with C++20 and Qt 6.10, following MVP (Model-View-Presenter) architecture pattern.

## Features

- **Fast Log Loading**: Load 5MB files within 3 seconds with lazy loading
- **Advanced Filtering**: Filter by log level, tag, and regular expressions
- **Real-time Updates**: Filter results update within 500ms
- **Regex Support**: Full PCRE (Perl-Compatible Regular Expression) syntax
- **Table Interaction**: Sort, select, and copy log entries
- **Customizable UI**: Change color schemes, adjust column widths, customize layouts
- **Settings Persistence**: Window geometry, column configurations, and color schemes saved
- **DPI-Aware**: Automatic high-DPI scaling for crisp display on modern monitors
- **Memory Efficient**: Memory usage ≤ 1.5x file size

## Architecture

SimpleLogView follows the **Model-View-Presenter (MVP)** pattern with design pattern-driven development:

- **Model Layer**: Data management and business logic (log parsing, filtering, searching)
- **View Layer**: UI components using Qt Widgets (table, toolbar, status bar)
- **Presenter Layer**: Coordination logic connecting Model and View

### Design Patterns Applied

- **Observer Pattern**: Model notifies Presenter of data changes
- **Strategy Pattern**: Pluggable filter and search algorithms
- **Composite Pattern**: UI component tree structure
- **Mediator Pattern**: Presenter coordinates between Model and View
- **Memento Pattern**: Window state and color scheme persistence

## Requirements

### Build Requirements

- **CMake**: 3.20 or higher
- **C++ Compiler**: C++20 compatible (GCC 10+, Clang 10+, MSVC 2019+)
- **Qt**: 6.10 or higher with Widgets, Core, and Gui modules
- **Platform**: Windows 10+, Linux, or macOS

**Note**: If you see "CMAKE_CXX_COMPILER not set" error, you need to install a C++ compiler. See [INSTALL_COMPILER.md](INSTALL_COMPILER.md) for detailed installation instructions.

### Runtime Requirements

- Minimum 8GB RAM recommended
- Modern multi-core processor
- Display resolution: 1024x768 minimum

## Building from Source

### Prerequisites

1. Install Qt 6.10 or higher from [Qt Official Site](https://www.qt.io/download)
2. Install CMake 3.20 or higher from [CMake Official Site](https://cmake.org/download/)
3. Install a C++20 compatible compiler:
   - **Windows**: Visual Studio 2019 or later with C++20 support
   - **Linux**: GCC 10+ or Clang 10+
   - **macOS**: Xcode Command Line Tools with Clang 10+

### Windows Build

#### Option 1: Using Visual Studio (Recommended for VS 2022 users)

**Quick Start**:
```bash
# Generate Visual Studio solution
generate_vs_sln.bat

# Or from VS Developer Command Prompt
generate_vs_sln_from_cmd.bat
```

This generates `build/SimpleLogView.sln` which you can open in Visual Studio 2022.

**Note**: Visual Studio requires MSVC version of Qt. If you only have `mingw_64` Qt, you need to:
- Reinstall Qt with MSVC compiler selected, OR
- Use MinGW-w64 compiler (see [INSTALL_COMPILER.md](INSTALL_COMPILER.md))

See [VISUAL_STUDIO_GUIDE.md](VISUAL_STUDIO_GUIDE.md) for detailed Visual Studio setup instructions.

#### Option 2: Using MinGW-w64 Compiler

**Quick Start**:
```bash
# Double-click build.bat in project root
# Or run: build.ps1 in PowerShell
```

**Manual Build**:
```bash
# Open Qt Command Prompt (MinGW or MSVC)
cd path/to/SimpleLogView
mkdir build
cd build
cmake .. -G "MinGW Makefiles"  # or "Visual Studio 16 2019" for MSVC
cmake --build . --config Release
```

**Note**: Qt 6.10.1 is configured at `E:\Qt\6.10.1\mingw_64`. See [BUILD_INSTRUCTIONS.md](BUILD_INSTRUCTIONS.md) for detailed build instructions.

### Linux Build

```bash
cd path/to/SimpleLogView
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

### macOS Build

```bash
cd path/to/SimpleLogView
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(sysctl -n hw.ncpu)
```

### Running the Application

After building, the executable will be in the `build/bin` directory:

```bash
# Windows
build/bin/SimpleLogView.exe

# Linux/macOS
build/bin/SimpleLogView
```

## Log Format

SimpleLogView supports log files in the following format:

```
[LEVEL]TIME[PID,TID] tag:TAG MESSAGE
```

**Examples**:
```
[INFO]2026-01-19 10:30:45[12345,67890] tag:Network Connection established
[ERROR]2026-01-19 10:31:12[12345,67891] tag:Database Failed to connect to database
[DEBUG]2026-01-19 10:32:01[12345,67892] tag:Cache Cache hit rate: 95%
[WARNING]2026-01-19 10:33:22[12345,67893] tag:Memory High memory usage detected
```

**Format Specification**:
- **LEVEL**: Log level (INFO, DEBUG, WARNING, ERROR, etc.) - case-insensitive
- **TIME**: Timestamp in any format
- **PID**: Process ID (integer)
- **TID**: Thread ID (integer)
- **TAG**: Component or category name
- **MESSAGE**: Log message content (UTF-8 encoding)

## Usage

### Opening Log Files

1. Click the "Import Log File" button in the toolbar
2. Select a `.log` file from the file dialog
3. The file loads and displays in the table within 3 seconds (for 5MB files)

### Filtering Logs

**Level Filter**:
1. Click the level filter dropdown in the toolbar
2. Check/uncheck log levels to show/hide
3. Table updates in real-time within 500ms

**Tag Filter**:
1. Click the tag filter dropdown in the toolbar
2. Check/uncheck tags to show/hide
3. Table updates in real-time within 500ms

**Regex Filter**:
1. Enter a regular expression in the regex input field
2. Click the "Filter" button (or press Enter)
3. Matching entries display with highlighted text within 500ms
4. Invalid regex shows an error dialog

### Table Interaction

**Sorting**:
- Click column headers to sort ascending
- Click again to sort descending

**Selection**:
- Single click to select one row
- Ctrl+click for multi-selection
- Shift+click for range selection

**Copying**:
- Select rows and press Ctrl+C
- Or right-click and select "Copy"
- Clipboard contains original log format

### Display Settings

1. Click the "Display Settings" button in the toolbar
2. Customize colors for each log level
3. Adjust regex highlight color
4. Click "OK" to apply or "Cancel" to discard

## Performance Targets

SimpleLogView meets the following performance requirements:

| Metric | Target | Implementation |
|--------|--------|----------------|
| File Loading (5MB) | ≤ 3 seconds | Chunked QFile + lazy loading |
| Filter Response | ≤ 500ms | Cached lookups + ranges |
| UI Responsiveness | ≤ 100ms | Qt signal/slot optimization |
| Memory Usage | ≤ 1.5x file size | SSO + string_view |
| Maximum File Size | 70MB | Streaming/chunked loading |

## Code Style

This project follows the [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html).

### Formatting

The project includes a `.clang-format` configuration file. To format your code:

```bash
# Format all files
clang-format -i src/**/*.cpp src/**/*.h

# Format specific file
clang-format -i src/main.cpp
```

### Doxygen Comments

All public APIs include Doxygen comments with:
- `@brief`: Brief description
- `@details`: Detailed explanation
- `@pattern`: Design pattern role (if applicable)
- `@role`: Pattern participant (e.g., ConcreteSubject, Mediator)

## Project Structure

```
SimpleLogView/
├── src/                      # Source code
│   ├── models/               # Model layer (data + business logic)
│   ├── views/                # View layer (Qt Widgets)
│   ├── presenters/           # Presenter layer (coordination)
│   ├── utils/                # Utility classes (parsers, settings)
│   ├── widgets/              # Custom Qt widgets
│   └── main.cpp             # Application entry point
├── tests/                    # Tests
│   ├── unit/                # Unit tests
│   ├── integration/          # Integration tests
│   └── performance/         # Performance benchmarks
├── docs/                     # Documentation
│   ├── patterns/            # Design pattern documentation
│   └── adr/                # Architecture Decision Records
├── resources/                # Resources
│   ├── icons/               # High-DPI icons (@2x naming)
│   └── themes/              # Color schemes and QSS files
├── specs/                    # Feature specifications
│   └── 1-log-viewer/       # Log viewer feature
├── CMakeLists.txt           # Build configuration
├── .clang-format            # Code style configuration
└── README.md               # This file
```

## Development

### Adding New Features

1. Implement Model layer in `src/models/`
2. Implement Presenter layer in `src/presenters/`
3. Implement View layer in `src/views/`
4. Follow MVP pattern: View → Presenter → Model
5. Add Doxygen comments with pattern annotations
6. Format code with `.clang-format`

### Running Tests

```bash
# Build tests
cd build
cmake --build . --target test

# Run all tests
ctest

# Run specific test
./tests/unit/test_LogModel
```

## License

This project is developed for educational and research purposes following design pattern-driven development principles.

## Contributing

Contributions are welcome! Please:

1. Follow the Google C++ Style Guide
2. Add tests for new features
3. Include Doxygen comments with pattern annotations
4. Format code with `.clang-format`
5. Update documentation as needed

## Support

For issues, questions, or feature requests, please open an issue on the project repository.

## Acknowledgments

- Qt Framework for providing excellent cross-platform UI toolkit
- Google C++ Style Guide for code quality standards
- Design Patterns: Elements of Reusable Object-Oriented Software (GoF)
