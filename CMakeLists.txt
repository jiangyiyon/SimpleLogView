cmake_minimum_required(VERSION 3.20)
project(SimpleLogView VERSION 1.0.0 LANGUAGES CXX)

# Set C++20 standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Set Qt 6.10.1 path (adjust if Qt is installed elsewhere)
# Note: For Visual Studio, use MSVC Qt version (e.g., msvc2019_64 or msvc2022_64)
# For MinGW-w64, use mingw_64 Qt version
if(WIN32)
    # Windows: Set Qt path for Visual Studio MSVC
    if(DEFINED ENV{QTDIR})
        set(CMAKE_PREFIX_PATH $ENV{QTDIR} CACHE PATH "Qt installation path from environment")
    else()
        # Try common MSVC Qt installation paths
        if(EXISTS "C:/Qt/6.10.1/msvc2022_64")
            set(CMAKE_PREFIX_PATH "C:/Qt/6.10.1/msvc2022_64" CACHE PATH "Qt 6.10.1 MSVC 2022 64-bit installation path")
        elseif(EXISTS "C:/Qt/6.10.1/msvc2019_64")
            set(CMAKE_PREFIX_PATH "C:/Qt/6.10.1/msvc2019_64" CACHE PATH "Qt 6.10.1 MSVC 2019 64-bit installation path")
        elseif(EXISTS "E:/Qt/6.10.1/msvc2022_64")
            set(CMAKE_PREFIX_PATH "E:/Qt/6.10.1/msvc2022_64" CACHE PATH "Qt 6.10.1 MSVC 2022 64-bit installation path")
        elseif(EXISTS "E:/Qt/6.10.1/msvc2019_64")
            set(CMAKE_PREFIX_PATH "E:/Qt/6.10.1/msvc2019_64" CACHE PATH "Qt 6.10.1 MSVC 2019 64-bit installation path")
        elseif(EXISTS "C:/Qt/6.10.1/mingw_64")
            set(CMAKE_PREFIX_PATH "C:/Qt/6.10.1/mingw_64" CACHE PATH "Qt 6.10.1 installation path")
        endif()
    endif()
    
    # Try to find MinGW compiler in common locations (only if needed for MinGW)
    if(NOT CMAKE_C_COMPILER)
        if(EXISTS "C:/msys64/ucrt64/bin/gcc.exe")
            set(CMAKE_C_COMPILER "C:/msys64/ucrt64/bin/gcc.exe" CACHE FILEPATH "MinGW C compiler")
            set(CMAKE_CXX_COMPILER "C:/msys64/ucrt64/bin/g++.exe" CACHE FILEPATH "MinGW C++ compiler")
        elseif(EXISTS "C:/mingw64/bin/gcc.exe")
            set(CMAKE_C_COMPILER "C:/mingw64/bin/gcc.exe" CACHE FILEPATH "MinGW C compiler")
            set(CMAKE_CXX_COMPILER "C:/mingw64/bin/g++.exe" CACHE FILEPATH "MinGW C++ compiler")
        elseif(EXISTS "C:/msys64/mingw64/bin/gcc.exe")
            set(CMAKE_C_COMPILER "C:/msys64/mingw64/bin/gcc.exe" CACHE FILEPATH "MinGW C compiler")
            set(CMAKE_CXX_COMPILER "C:/msys64/mingw64/bin/g++.exe" CACHE FILEPATH "MinGW C++ compiler")
        endif()
    endif()

    # Set Make program if found
    if(NOT CMAKE_MAKE_PROGRAM)
        if(EXISTS "C:/msys64/ucrt64/bin/mingw32-make.exe")
            set(CMAKE_MAKE_PROGRAM "C:/msys64/ucrt64/bin/mingw32-make.exe" CACHE FILEPATH "MinGW Make program")
        elseif(EXISTS "C:/mingw64/bin/mingw32-make.exe")
            set(CMAKE_MAKE_PROGRAM "C:/mingw64/bin/mingw32-make.exe" CACHE FILEPATH "MinGW Make program")
        elseif(EXISTS "C:/msys64/mingw64/bin/mingw32-make.exe")
            set(CMAKE_MAKE_PROGRAM "C:/msys64/mingw64/bin/mingw32-make.exe" CACHE FILEPATH "MinGW Make program")
        endif()
    endif()
elseif(UNIX AND NOT APPLE)
    # Linux: Use system Qt or set path below
    # set(CMAKE_PREFIX_PATH "/usr/lib/cmake/Qt6" CACHE PATH "Qt 6 installation path")
elseif(APPLE)
    # macOS: Use Homebrew Qt or set path below
    # set(CMAKE_PREFIX_PATH "/usr/local/Cellar/qt@6/6.10.1" CACHE PATH "Qt 6.10.1 installation path")
endif()

# Enable Qt automatic MOC, UIC, and RCC
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Set output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Find Qt 6.10 packages
find_package(Qt6 6.10.1 REQUIRED COMPONENTS Core Gui Widgets)

# Google C++ Style Guide compilation options
if(MSVC)
    # MSVC compiler flags - Remove warning-as-error flag
    add_compile_options(/W4 /utf-8)
    # Remove /WX (warnings as errors) flag to allow warnings without failing the build
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
else()
    # GCC/Clang compiler flags
    add_compile_options(-Wall -Wextra -pedantic)
    # Remove -Werror (warnings as errors) flag
endif()

# Source files - Only include existing files
set(SOURCES
    src/main.cpp
)

# Header files - Only include existing headers if any
set(HEADERS
)

# Create executable
add_executable(${PROJECT_NAME}
    ${SOURCES}
    ${HEADERS}
)

# Link Qt libraries
target_link_libraries(${PROJECT_NAME}
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
)

# Include directories
target_include_directories(${PROJECT_NAME}
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Installation rules
install(TARGETS ${PROJECT_NAME}
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# Print configuration summary
message(STATUS "=========================================")
message(STATUS "  SimpleLogView Configuration Summary")
message(STATUS "=========================================")
message(STATUS "  Version: ${PROJECT_VERSION}")
message(STATUS "  C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "  Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  Qt Version: ${Qt6_VERSION}")
message(STATUS "  Install Prefix: ${CMAKE_INSTALL_PREFIX}")
message(STATUS "  Qt Path: ${CMAKE_PREFIX_PATH}")
message(STATUS "=========================================")