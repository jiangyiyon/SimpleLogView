#ifndef TEST_BASE_H
#define TEST_BASE_H

#include <gtest/gtest.h>
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QTextStream>
#include <QString>
#include <QStringList>
#include <string>

/**
 * @brief Base test fixture for Google Test
 *
 * @details Provides common test utilities including:
 * - Qt application setup
 * - Temporary file/directory management
 * - Test data generation
 * - File I/O helpers
 *
 * @pattern None (Test utility)
 *
 * @note All test fixtures should inherit from this class
 *       to ensure consistent test environment setup/teardown.
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
class TestBase : public ::testing::Test {
protected:
    // Constructor
    TestBase();

    // Destructor
    ~TestBase() override = default;

    // Set up test environment
    void SetUp() override;

    // Tear down test environment
    void TearDown() override;

    // Qt application instance (use existing or create if none exists)
    static QCoreApplication* app;

    // Temporary directory for test files
    QTemporaryDir temp_dir_;

    // Helper methods

    /**
     * @brief Create a temporary test file
     *
     * @param filename The filename to create
     * @param content The content to write to the file
     * @return Full path to the created file
     */
    QString createTestFile(const QString& filename, const QString& content);

    /**
     * @brief Create a temporary test file from lines
     *
     * @param filename The filename to create
     * @param lines List of lines to write to the file
     * @return Full path to the created file
     */
    QString createTestFileFromLines(const QString& filename, const QStringList& lines);

    /**
     * @brief Read all content from a file
     *
     * @param filepath The file path to read
     * @return File content as string
     */
    QString readFile(const QString& filepath) const;

    /**
     * @brief Read all lines from a file
     *
     * @param filepath The file path to read
     * @return List of lines in the file
     */
    QStringList readLines(const QString& filepath) const;

    /**
     * @brief Append content to a file
     *
     * @param filepath The file path to append to
     * @param content The content to append
     * @return True if successful
     */
    bool appendToFile(const QString& filepath, const QString& content);

    /**
     * @brief Check if a file exists
     *
     * @param filepath The file path to check
     * @return True if file exists
     */
    bool fileExists(const QString& filepath) const;

    /**
     * @brief Get the temporary directory path
     *
     * @return Path to temporary directory
     */
    QString getTempDirPath() const;

    /**
     * @brief Create a valid log entry string
     *
     * @param level Log level (e.g., "INFO")
     * @param tag Log tag (e.g., "Network")
     * @param message Log message
     * @return Formatted log entry string
     */
    static QString createLogEntry(
        const QString& level,
        const QString& tag,
        const QString& message
    );

    /**
     * @brief Create a valid log entry string with PID/TID
     *
     * @param level Log level
     * @param timestamp Timestamp
     * @param pid Process ID
     * @param tid Thread ID
     * @param tag Log tag
     * @param message Log message
     * @return Formatted log entry string
     */
    static QString createLogEntry(
        const QString& level,
        const QString& timestamp,
        int pid,
        int tid,
        const QString& tag,
        const QString& message
    );

    /**
     * @brief Generate a sample log file for testing
     *
     * @param line_count Number of lines to generate
     * @param filepath Output file path
     * @return True if successful
     */
    static bool generateSampleLogFile(const QString& filepath, int line_count = 100);

    /**
     * @brief Assert two strings are equal with message
     *
     * @param expected Expected string
     * @param actual Actual string
     * @param message Custom message
     */
    static void assertStringEquals(
        const QString& expected,
        const QString& actual,
        const std::string& message = ""
    );
};

#endif // TEST_BASE_H