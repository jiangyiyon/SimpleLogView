#include <gtest/gtest.h>
#include <QCoreApplication>

// Test main function
int main(int argc, char** argv) {
    // Initialize Qt application (required for Qt-based tests)
    QCoreApplication app(argc, argv);

    // Initialize Google Test
    ::testing::InitGoogleTest(&argc, argv);

    // Run all tests
    return RUN_ALL_TESTS();
}
