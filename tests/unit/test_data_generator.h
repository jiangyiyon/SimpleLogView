#ifndef TEST_DATA_GENERATOR_H
#define TEST_DATA_GENERATOR_H

#include <QString>
#include <QStringList>
#include <QDateTime>
#include <QRandomGenerator>
#include <vector>
#include <string>

/**
 * @brief Test data generator for sample log files
 *
 * @details Generates realistic sample log data for testing purposes.
 * Supports various log levels, tags, and message patterns.
 *
 * @pattern None (Test utility)
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
class TestDataGenerator {
public:
    // Log level definitions
    static const QStringList LOG_LEVELS;

    // Log tag definitions
    static const QStringList LOG_TAGS;

    // Sample message templates
    static const QStringList MESSAGE_TEMPLATES;

    /**
     * @brief Generate a single log entry
     *
     * @param level Log level (default: random)
     * @param tag Log tag (default: random)
     * @param message Log message (default: random)
     * @param timestamp Timestamp (default: current time)
     * @param pid Process ID (default: random)
     * @param tid Thread ID (default: random)
     * @return Formatted log entry string
     */
    static QString generateLogEntry(
        const QString& level = QString(),
        const QString& tag = QString(),
        const QString& message = QString(),
        const QDateTime& timestamp = QDateTime(),
        int pid = -1,
        int tid = -1
    );

    /**
     * @brief Generate multiple log entries
     *
     * @param count Number of entries to generate
     * @return List of log entry strings
     */
    static QStringList generateLogEntries(int count);

    /**
     * @brief Generate a sample log file
     *
     * @param filepath Output file path
     * @param line_count Number of lines to generate
     * @return True if successful
     */
    static bool generateLogFile(const QString& filepath, int line_count = 100);

    /**
     * @brief Generate a large log file (for performance testing)
     *
     * @param filepath Output file path
     * @param size_mb Target file size in megabytes
     * @return True if successful
     */
    static bool generateLargeLogFile(const QString& filepath, double size_mb);

    /**
     * @brief Generate a log file with specific level distribution
     *
     * @param filepath Output file path
     * @param total_lines Total number of lines
     * @param level_counts Map of level names to line counts
     * @return True if successful
     */
    static bool generateLogWithLevelDistribution(
        const QString& filepath,
        int total_lines,
        const std::vector<std::pair<QString, int>>& level_counts
    );

    /**
     * @brief Generate a log file with specific tag distribution
     *
     * @param filepath Output file path
     * @param total_lines Total number of lines
     * @param tag_counts Map of tag names to line counts
     * @return True if successful
     */
    static bool generateLogWithTagDistribution(
        const QString& filepath,
        int total_lines,
        const std::vector<std::pair<QString, int>>& tag_counts
    );

    /**
     * @brief Generate a log file with Chinese and English text
     *
     * @param filepath Output file path
     * @param line_count Number of lines to generate
     * @return True if successful
     */
    static bool generateMultilingualLogFile(const QString& filepath, int line_count = 50);

    /**
     * @brief Generate a log file with malformed lines
     *
     * @param filepath Output file path
     * @param line_count Total number of lines
     * @param malformed_ratio Ratio of malformed lines (0.0 to 1.0)
     * @return True if successful
     */
    static bool generateLogWithMalformedLines(
        const QString& filepath,
        int line_count,
        double malformed_ratio
    );

private:
    /**
     * @brief Get a random log level
     *
     * @return Random level from LOG_LEVELS
     */
    static QString getRandomLevel();

    /**
     * @brief Get a random log tag
     *
     * @return Random tag from LOG_TAGS
     */
    static QString getRandomTag();

    /**
     * @brief Get a random message template
     *
     * @return Random message from MESSAGE_TEMPLATES
     */
    static QString getRandomMessage();

    /**
     * @brief Get a random process ID
     *
     * @return Random PID between 1000 and 9999
     */
    static int getRandomPid();

    /**
     * @brief Get a random thread ID
     *
     * @return Random TID between 1000 and 9999
     */
    static int getRandomTid();

    /**
     * @brief Get a random timestamp
     *
     * @param seconds_ago Number of seconds ago from now
     * @return Timestamp string
     */
    static QString getRandomTimestamp(int seconds_ago = 0);
};

#endif // TEST_DATA_GENERATOR_H
