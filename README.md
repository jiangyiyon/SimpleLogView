# SimpleLogView

A high-performance desktop log viewer application built with C++20 and Qt 6.10, implementing MVP architecture with design pattern-driven development.

## Features

- **Fast File Loading**: Load 5MB log files within 3 seconds
- **Real-time Filtering**: Filter by log level, tag, and regular expressions with <500ms response
- **MVP Architecture**: Clean separation of Model, View, and Presenter layers
- **Design Patterns**: Observer, Strategy, Composite, Mediator, and Memento patterns
- **High-DPI Support**: Automatic scaling for different display resolutions
- **Customizable Themes**: Dark/light themes with custom color schemes
- **Efficient Memory**: Memory usage ≤ 1.5x file size using lazy loading

## Technology Stack

- **Language**: C++20
- **Framework**: Qt 6.10 (Widgets, Core, Gui)
- **Build System**: CMake 3.20+
- **Testing**: Google Test
- **Pattern**: Model-View-Presenter (MVP)
- **Architecture**: Desktop application

## Prerequisites

### Software Requirements

- **Compiler**: C++20 compatible (GCC 10+, Clang 12+, MSVC 2022 17.5+)
- **CMake**: Version 3.20 or higher
- **Qt**: Version 6.10 or higher
- **Operating System**:
  - Windows 10 or later (primary target)
  - Linux (GCC 10+)
  - macOS (Clang 12+)

### Hardware Requirements

- **Minimum**:
  - RAM: 4 GB
  - CPU: Dual-core (any modern processor)
  - Storage: 100 MB free disk space

- **Recommended**:
  - RAM: 8 GB or higher
  - CPU: Quad-core or higher
  - Storage: 500 MB free disk space

## Building

### Windows (MSVC)

```bash
# Install Qt 6.10 from https://www.qt.io/download
# Install Visual Studio 2022 with C++ support
# Install CMake from https://cmake.org/download/

# Set Qt path (replace with your installation)
set Qt_DIR=C:\Qt\6.10.0\msvc2019_64\lib\cmake\Qt6

# Create build directory
mkdir build
cd build

# Configure CMake (Release build)
cmake -DCMAKE_BUILD_TYPE=Release ..

# Build
cmake --build . --config Release

# Run
.\bin\SimpleLogView.exe
```

### Linux (GCC)

```bash
# Install dependencies
sudo apt update
sudo apt install qt6-base-dev qt6-tools-dev cmake build-essential

# Create build directory
mkdir build
cd build

# Configure CMake (Release build)
cmake -DCMAKE_BUILD_TYPE=Release ..

# Build
cmake --build . --config Release -- -j$(nproc)

# Run
./bin/SimpleLogView
```

### macOS (Clang)

```bash
# Install Qt 6 via Homebrew
brew install qt@6
brew install cmake

# Create build directory
mkdir build
cd build

# Configure CMake (Release build)
cmake -DCMAKE_PREFIX=/usr/local/Cellar/qt@6 -DCMAKE_BUILD_TYPE=Release ..

# Build
cmake --build . --config Release -- -j$(sysctl -n hw.ncpu)

# Run
./bin/SimpleLogView
```

## Running Tests

```bash
# From build directory
cd build

# Run all tests
ctest --output-on-failure

# Run tests with verbose output
ctest -V

# Run specific test executable
./bin/SimpleLogView_tests
```

## Project Structure

```
SimpleLogView/
├── src/                    # Source code
│   ├── models/            # Model layer (data and business logic)
│   ├── views/             # View layer (UI components)
│   ├── presenters/        # Presenter layer (coordination logic)
│   ├── utils/             # Utility classes and helpers
│   ├── widgets/           # Custom Qt widgets
│   └── main.cpp           # Application entry point
├── tests/                 # Tests
│   ├── unit/              # Unit tests (Model: ≥90%, Presenter: ≥85%)
│   ├── integration/       # Integration tests (pattern collaboration)
│   └── performance/       # Performance tests (3s load, 500ms filter)
├── docs/                  # Documentation
│   ├── patterns/          # Design pattern documentation
│   └── adr/              # Architecture Decision Records
├── resources/             # UI resources
│   ├── icons/            # High-DPI assets (@2x naming)
│   └── themes/           # Color schemes and themes
├── specs/                 # Feature specifications
│   └── 1-log-viewer/     # Current feature implementation
├── .specify/             # Specification and planning
├── CMakeLists.txt        # Build configuration
└── README.md             # This file
```

## Usage

### Opening Log Files

1. Launch SimpleLogView
2. Click the "Import Log File" button (or File → Open)
3. Select a .log file in UTF-8 format
4. The file will be parsed and displayed in a 6-column table:
   - Level: Log level (info, debug, warning, error, etc.)
   - Time: Timestamp
   - Process ID: Process identifier
   - Thread ID: Thread identifier
   - Tag: Component tag
   - Content: Message content

### Filtering Logs

- **Level Filter**: Select log levels to display (e.g., only errors)
- **Tag Filter**: Select tags to filter by component
- **Regex Filter**: Enter a PCRE regular expression to search for patterns
- **Combinations**: All active filters use AND logic (all must match)

### Table Interaction

- **Sorting**: Click column headers to sort (ascending/descending)
- **Selection**: Ctrl+click for multiple selection, Shift+click for range selection
- **Copy**: Press Ctrl+C or right-click → Copy to copy selected rows to clipboard
- **Column Widths**: Drag column borders to adjust widths

### Customization

- **Display Settings**: Click "Display Settings" to customize colors and themes
- **Color Schemes**: Change colors for log levels and regex highlights
- **Themes**: Switch between dark, light, and default themes
- **Window Layout**: Window size, position, and column widths persist between sessions

## Log Format

The application supports log files in the following format:

```
[LEVEL]TIME[PID,TID] tag:TAG MESSAGE
```

**Example**:
```
[INFO]2026-01-19 10:30:45[1234,5678] tag:Network Connection established
[ERROR]2026-01-19 10:30:46[1234,5678] tag:Database Failed to connect to database
[DEBUG]2026-01-19 10:30:47[1234,5679] tag:Cache Cache miss for key: user_123
```

**Fields**:
- `LEVEL`: Log level (case-insensitive)
- `TIME`: Timestamp (ISO 8601 or similar)
- `PID`: Process ID
- `TID`: Thread ID
- `TAG`: Component tag (after "tag:" prefix)
- `MESSAGE`: Full message content

## Performance Requirements

- **File Loading**: 5MB file loads within 3 seconds
- **Filter Response**: Filters update within 500ms
- **Memory Usage**: ≤ 1.5x file size (e.g., 7.5MB for 5MB file)
- **UI Responsiveness**: UI updates within 100ms for user actions
- **Max File Size**: Supports files up to 70MB
- **Loading Progress**: Progress updates at minimum frequency of 1 second

## Development

### Incremental Delivery

The project follows incremental delivery with 4 increments:

1. **Increment 1.0 (Weeks 1-2)**: Basic Log Viewer - MVP Pattern Foundation
2. **Increment 2.0 (Weeks 3-4)**: Search Functionality - Strategy Pattern Application
3. **Increment 3.0 (Weeks 5-6)**: Filter System - Composite Pattern Application
4. **Increment 4.0 (Weeks 7-8)**: Display Customization - Memento Pattern Application

See `specs/1-log-viewer/tasks.md` for complete task breakdown.

### Design Patterns

The application implements the following design patterns:

- **Observer Pattern**: File loading notifications (Model → Presenter → View)
- **Strategy Pattern**: Pluggable search algorithms (regex vs. simple text)
- **Composite Pattern**: Filter combinations (level AND tag)
- **Mediator Pattern**: Presenter coordinating Model and View
- **Memento Pattern**: Window state save/restore
- **Decorator Pattern**: Text highlighting for regex matches

### Code Style

The project follows the [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html).

### Commit Format

Commits follow the pattern: `[Pattern] Description`

Examples:
- `[Observer] Add file loading notification system`
- `[Strategy] Implement regex search algorithm`
- `[MVP] Create MainPresenter class`

## Documentation

- **Feature Specification**: See `specs/1-log-viewer/spec.md`
- **Implementation Plan**: See `specs/1-log-viewer/plan.md`
- **Data Model**: See `specs/1-log-viewer/data-model.md`
- **Research**: See `specs/1-log-viewer/research.md`
- **Quickstart**: See `specs/1-log-viewer/quickstart.md`
- **Tasks**: See `specs/1-log-viewer/tasks.md`
- **Design Patterns**: See `docs/patterns/`
- **Architecture Decisions**: See `docs/adr/`

## Troubleshooting

### CMake cannot find Qt

```bash
# Set Qt path explicitly
cmake -DCMAKE_PREFIX=/path/to/qt/6.10.0 ..
```

### C++20 features not recognized

```bash
# Verify compiler version
g++ --version  # GCC 10+, Clang 12+, or MSVC 2022 17.5+

# Set C++20 standard explicitly
cmake -DCMAKE_CXX_STANDARD=20 ..
```

### Application crashes on file load

Check for NULL pointers and exceptions. Add debug output:
```cpp
qDebug() << "Loading file:" << filePath;
```

### Memory usage exceeds 1.5x file size

Enable lazy loading and check for memory leaks:
```bash
# Linux
valgrind --leak-check=full ./src/SimpleLogView

# Windows (Visual Studio Diagnostics Tools)
_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF);
```

## Contributing

Contributions are welcome! Please follow these guidelines:

1. Follow Google C++ Style Guide
2. Write tests for new features (Model: ≥90%, Presenter: ≥85%)
3. Document design patterns with Doxygen comments
4. Use commit format: `[Pattern] Description`
5. Update relevant documentation
6. Ensure all tests pass before submitting

## License

[License information to be added]

## Contact

[Contact information to be added]

## Acknowledgments

- Qt Framework for cross-platform GUI development
- Google Test for testing framework
- Design patterns from "Head First Design Patterns"
- Constitution guidelines for pattern-driven development

---

**Version**: 1.0.0
**Last Updated**: 2026-01-19
**Status**: In Development (Phase 1: Setup)
