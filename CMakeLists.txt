cmake_minimum_required(VERSION 3.20)
project(SimpleLogView VERSION 1.0.0 LANGUAGES CXX)

# C++20 Standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Qt 6.10 Dependencies - Adding Qt Test module
find_package(Qt6 REQUIRED COMPONENTS Core Concurrent Gui Widgets Test)

# Google Test
# First check if googletest directory exists in project root
if(EXISTS "${CMAKE_SOURCE_DIR}/googletest/CMakeLists.txt")
    # Use manually downloaded googletest
    message(STATUS "Using manually downloaded Google Test from: ${CMAKE_SOURCE_DIR}/googletest")
    add_subdirectory(${CMAKE_SOURCE_DIR}/googletest ${CMAKE_BINARY_DIR}/googletest)
else()
    # Download Google Test via FetchContent
    include(FetchContent)
    FetchContent_Declare(
      googletest
      GIT_REPOSITORY https://github.com/google/googletest.git
      GIT_TAG release-1.12.1
      GIT_SHALLOW TRUE
    )
    # For Windows: Prevent overriding the parent project's compiler/linker settings
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    # Set timeout for downloads
    set(FETCHCONTENT_TIMEOUT 600 CACHE STRING "Timeout in seconds for fetch operations")
    FetchContent_MakeAvailable(googletest)
endif()

# Source files
set(SOURCES
    src/main.cpp
)

# Model Layer
file(GLOB MODEL_SOURCES
    src/models/*.cpp
)
set(SOURCES ${SOURCES} ${MODEL_SOURCES})

# View Layer
file(GLOB VIEW_SOURCES
    src/views/*.cpp
)
set(SOURCES ${SOURCES} ${VIEW_SOURCES})

# Add ColorSettingsDialog and HighlightDelegate explicitly
set(SOURCES ${SOURCES}
    src/views/ColorSettingsDialog.cpp
    src/views/HighlightDelegate.cpp
)

# Presenter Layer
file(GLOB PRESENTER_SOURCES
    src/presenters/*.cpp
)
set(SOURCES ${SOURCES} ${PRESENTER_SOURCES})

# Utils
file(GLOB UTIL_SOURCES
    src/utils/*.cpp
)
set(SOURCES ${SOURCES} ${UTIL_SOURCES})

# Widgets
file(GLOB WIDGET_SOURCES
    src/widgets/*.cpp
)
set(SOURCES ${SOURCES} ${WIDGET_SOURCES})

# Main executable
# WIN32 flag removes console window on Windows
if(WIN32)
    add_executable(${PROJECT_NAME} WIN32 ${SOURCES})
else()
    add_executable(${PROJECT_NAME} ${SOURCES})
endif()

# Include directories (modern CMake)
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/models
    ${CMAKE_SOURCE_DIR}/src/presenters
    ${CMAKE_SOURCE_DIR}/src/utils
    ${CMAKE_SOURCE_DIR}/src/views
)

# Link Qt libraries
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Concurrent
    Qt6::Gui
    Qt6::Widgets
)

# Google Test executable
add_executable(${PROJECT_NAME}_tests
    tests/tests_main.cpp
    tests/unit/test_base.cpp
    tests/unit/test_data_generator.cpp
    tests/unit/test_LogEntry.cpp
    tests/unit/test_LogParser.cpp
    tests/unit/test_ParsedLogData.cpp
    tests/integration/test_MvpIntegration.cpp
    tests/performance/benchmark_utils.cpp
    tests/performance/test_FileLoading.cpp
    ${MODEL_SOURCES}
    ${VIEW_SOURCES}
    ${PRESENTER_SOURCES}
    ${UTIL_SOURCES}
    ${WIDGET_SOURCES}
    resources/resources.qrc
)

# Include directories for tests
target_include_directories(${PROJECT_NAME}_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/models
    ${CMAKE_SOURCE_DIR}/src/presenters
    ${CMAKE_SOURCE_DIR}/src/utils
    ${CMAKE_SOURCE_DIR}/src/views
    ${Qt6_Test_INCLUDE_DIRS}
)

target_link_libraries(${PROJECT_NAME}_tests PRIVATE
    Qt6::Core
    Qt6::Concurrent
    Qt6::Gui
    Qt6::Widgets
    Qt6::Test  # Added Qt6::Test here instead of separately
    GTest::gtest
)

# Enable testing
enable_testing()
include(GoogleTest)
gtest_discover_tests(${PROJECT_NAME}_tests)

# Qt MOC (Meta-Object Compiler)
set_target_properties(${PROJECT_NAME} PROPERTIES
    AUTOMOC ON
    AUTORCC ON
    AUTOUIC ON
)

set_target_properties(${PROJECT_NAME}_tests PROPERTIES
    AUTOMOC ON
    AUTORCC ON
    AUTOUIC ON
)

# Compiler warnings
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4)
    target_compile_options(${PROJECT_NAME}_tests PRIVATE /W4)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(${PROJECT_NAME}_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Google C++ Style Guide compliance
target_compile_options(${PROJECT_NAME} PRIVATE
    $<$<CXX_COMPILER_ID:GNU>:
        -Wno-zero-length-array
    >
    $<$<CXX_COMPILER_ID:Clang>:
        -Wno-zero-length-array
    >
)

# Resources - Add qrc files to sources (AUTORCC will process them)
list(APPEND SOURCES resources/resources.qrc)

# Installation
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
)
