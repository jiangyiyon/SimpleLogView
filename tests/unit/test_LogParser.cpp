#include "test_base.h"
#include "utils/LogParser.h"
#include "models/LogEntry.h"
#include <gtest/gtest.h>

/**
 * @brief Unit tests for LogParser log format parsing
 *
 * @details Tests parsing of log format: [LEVEL]TIME[PID,TID] tag:TAG MESSAGE
 * including valid/invalid formats, extraction methods, and error handling.
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
class TestLogParser : public TestBase {
protected:
    LogParser parser;

    // Helper to create valid log line
    QString createValidLogLine(
        const QString& level,
        const QString& tag,
        const QString& message
    ) {
        QString timestamp = "2026-01-19 10:30:45";
        return QString("[%1]%2[1234,5678] tag:%3 %4")
            .arg(level)
            .arg(timestamp)
            .arg(tag)
            .arg(message);
    }
};

// Test: parseLine with valid format
TEST_F(TestLogParser, ParseLineWithValidFormat) {
    QString line = createValidLogLine("INFO", "Network", "Connection established");

    LogParser::ParseResult result = parser.parseLine(line, 1);

    EXPECT_TRUE(result.success);
    EXPECT_TRUE(result.error_message.isEmpty());
    EXPECT_EQ(result.entry.line_number, 1);
    EXPECT_EQ(result.entry.level, "info"); // Lowercase
    EXPECT_EQ(result.entry.tag, "Network");
    EXPECT_EQ(result.entry.content, "Connection established");
}

// Test: parseLine converts level to lowercase
TEST_F(TestLogParser, ParseLineConvertsLevelToLowercase) {
    QString line = createValidLogLine("ERROR", "Database", "Query failed");

    LogParser::ParseResult result = parser.parseLine(line, 1);

    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.entry.level, "error");
    EXPECT_NE(result.entry.level, "ERROR");
}

// Test: parseLine extracts process ID
TEST_F(TestLogParser, ParseLineExtractsProcessId) {
    QString line = createValidLogLine("INFO", "Network", "Test");

    LogParser::ParseResult result = parser.parseLine(line, 1);

    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.entry.process_id, 1234);
}

// Test: parseLine extracts thread ID
TEST_F(TestLogParser, ParseLineExtractsThreadId) {
    QString line = createValidLogLine("INFO", "Network", "Test");

    LogParser::ParseResult result = parser.parseLine(line, 1);

    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.entry.thread_id, 5678);
}

// Test: parseLine extracts timestamp
TEST_F(TestLogParser, ParseLineExtractsTimestamp) {
    QString line = createValidLogLine("INFO", "Network", "Test");

    LogParser::ParseResult result = parser.parseLine(line, 1);

    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.entry.timestamp, "2026-01-19 10:30:45");
}

// Test: parseLine saves raw line
TEST_F(TestLogParser, ParseLineSavesRawLine) {
    QString line = createValidLogLine("INFO", "Network", "Connection established");

    LogParser::ParseResult result = parser.parseLine(line, 1);

    EXPECT_TRUE(result.success);
    EXPECT_EQ(QString::fromStdString(result.entry.raw_line), line);
}

// Test: parseLine handles Chinese characters
TEST_F(TestLogParser, ParseLineHandlesChineseCharacters) {
    QString line = "[INFO]2026-01-19 10:30:45[1234,5678] tag:Network 连接成功";

    LogParser::ParseResult result = parser.parseLine(line, 1);

    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.entry.content, "连接成功");
    EXPECT_TRUE(QString::fromStdString(result.entry.content).contains("连接"));
}

// Test: parseLine handles empty tag
TEST_F(TestLogParser, ParseLineHandlesEmptyTag) {
    QString line = "[INFO]2026-01-19 10:30:45[1234,5678] tag: Test message";

    LogParser::ParseResult result = parser.parseLine(line, 1);

    EXPECT_TRUE(result.success);
    EXPECT_TRUE(result.entry.tag.empty());
}

// Test: parseLine handles empty message
TEST_F(TestLogParser, ParseLineHandlesEmptyMessage) {
    QString line = "[INFO]2026-01-19 10:30:45[1234,5678] tag:Network";

    LogParser::ParseResult result = parser.parseLine(line, 1);

    EXPECT_TRUE(result.success);
    EXPECT_TRUE(result.entry.content.empty());
}

// Test: parseLine returns failure for invalid format (missing brackets)
TEST_F(TestLogParser, ParseLineFailsForMissingBrackets) {
    QString line = "INFO2026-01-19 10:30:45[1234,5678] tag:Network Test";

    LogParser::ParseResult result = parser.parseLine(line, 1);

    EXPECT_FALSE(result.success);
    EXPECT_FALSE(result.error_message.isEmpty());
}

// Test: parseLine returns failure for invalid format (missing PID,TID)
TEST_F(TestLogParser, ParseLineFailsForMissingProcessIds) {
    QString line = "[INFO]2026-01-19 10:30:45 tag:Network Test";

    LogParser::ParseResult result = parser.parseLine(line, 1);

    EXPECT_FALSE(result.success);
    EXPECT_FALSE(result.error_message.isEmpty());
}

// Test: parseLine returns failure for empty level
TEST_F(TestLogParser, ParseLineFailsForEmptyLevel) {
    QString line = "[INFO]2026-01-19 10:30:45[] tag:Network Test";

    LogParser::ParseResult result = parser.parseLine(line, 1);

    EXPECT_FALSE(result.success);
    EXPECT_FALSE(result.error_message.isEmpty());
}

// Test: parseLine handles different log levels
TEST_F(TestLogParser, ParseLineHandlesDifferentLogLevels) {
    QStringList levels = {"INFO", "DEBUG", "WARNING", "ERROR", "FATAL", "TRACE"};

    for (const QString& level : levels) {
        QString line = createValidLogLine(level, "Network", "Test");
        LogParser::ParseResult result = parser.parseLine(line, 1);

        EXPECT_TRUE(result.success) << "Failed to parse level: " << level.toStdString();
        EXPECT_EQ(result.entry.level, level.toLower().toStdString());
    }
}

// Test: parseLine handles large line numbers
TEST_F(TestLogParser, ParseLineHandlesLargeLineNumber) {
    int large_line_number = 1000000;
    QString line = createValidLogLine("INFO", "Network", "Test");

    LogParser::ParseResult result = parser.parseLine(line, large_line_number);

    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.entry.line_number, large_line_number);
}

// Test: parseLines with multiple lines
TEST_F(TestLogParser, ParseLinesWithMultipleLines) {
    std::vector<QString> lines = {
        createValidLogLine("INFO", "Network", "Line 1"),
        createValidLogLine("ERROR", "Database", "Line 2"),
        createValidLogLine("DEBUG", "Cache", "Line 3")
    };

    std::vector<LogParser::ParseResult> results = parser.parseLines(lines, 0);

    EXPECT_EQ(results.size(), 3);
    EXPECT_TRUE(results[0].success);
    EXPECT_TRUE(results[1].success);
    EXPECT_TRUE(results[2].success);
}

// Test: parseLines handles mixed valid and invalid lines
TEST_F(TestLogParser, ParseLinesHandlesMixedValidAndInvalid) {
    std::vector<QString> lines = {
        createValidLogLine("INFO", "Network", "Valid line"),
        "Invalid format line",
        createValidLogLine("ERROR", "Database", "Another valid line")
    };

    std::vector<LogParser::ParseResult> results = parser.parseLines(lines, 0);

    EXPECT_EQ(results.size(), 3);
    EXPECT_TRUE(results[0].success);
    EXPECT_FALSE(results[1].success);
    EXPECT_TRUE(results[2].success);
}

// Test: parseLines assigns correct line numbers
TEST_F(TestLogParser, ParseLinesAssignsCorrectLineNumbers) {
    std::vector<QString> lines = {
        createValidLogLine("INFO", "Network", "Line 1"),
        createValidLogLine("INFO", "Network", "Line 2"),
        createValidLogLine("INFO", "Network", "Line 3")
    };

    std::vector<LogParser::ParseResult> results = parser.parseLines(lines, 100);

    EXPECT_EQ(results.size(), 3);
    EXPECT_EQ(results[0].entry.line_number, 100);
    EXPECT_EQ(results[1].entry.line_number, 101);
    EXPECT_EQ(results[2].entry.line_number, 102);
}

// Test: isValidFormat returns true for valid format
TEST_F(TestLogParser, IsValidFormatReturnsTrueForValidFormat) {
    QString line = createValidLogLine("INFO", "Network", "Test");

    EXPECT_TRUE(parser.isValidFormat(line));
}

// Test: isValidFormat returns false for missing brackets
TEST_F(TestLogParser, IsValidFormatReturnsFalseForMissingBrackets) {
    QString line = "INFO2026-01-19 10:30:45[1234,5678] tag:Network Test";

    EXPECT_FALSE(parser.isValidFormat(line));
}

// Test: isValidFormat returns false for missing PID,TID
TEST_F(TestLogParser, IsValidFormatReturnsFalseForMissingProcessIds) {
    QString line = "[INFO]2026-01-19 10:30:45 tag:Network Test";

    EXPECT_FALSE(parser.isValidFormat(line));
}

// Test: isValidFormat returns false for empty line
TEST_F(TestLogParser, IsValidFormatReturnsFalseForEmptyLine) {
    QString line = "";

    EXPECT_FALSE(parser.isValidFormat(line));
}

// Test: Handle very long log lines
TEST_F(TestLogParser, ParseLongLogLine) {
    QString long_message(10000, 'A'); // 10k character message
    QString line = createValidLogLine("INFO", "Network", long_message);

    LogParser::ParseResult result = parser.parseLine(line, 1);

    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.entry.content.length(), 10000);
}

// Test: Handle special characters in message
TEST_F(TestLogParser, ParseLineWithSpecialCharacters) {
    QString message = "Test with special chars: !@#$%^&*()_+-=[]{}|;':\",./<>?";
    QString line = createValidLogLine("INFO", "Network", message);

    LogParser::ParseResult result = parser.parseLine(line, 1);

    EXPECT_TRUE(result.success);
    EXPECT_EQ(QString::fromStdString(result.entry.content), message);
}

// Test: Handle newlines in message (should be trimmed)
TEST_F(TestLogParser, ParseLineWithEmbeddedNewline) {
    QString line = "[INFO]2026-01-19 10:30:45[1234,5678] tag:Network Test\nwith\nnewlines";

    LogParser::ParseResult result = parser.parseLine(line, 1);

    EXPECT_TRUE(result.success);
    // Content should trim whitespace
    EXPECT_FALSE(QString::fromStdString(result.entry.content).contains('\n'));
}
