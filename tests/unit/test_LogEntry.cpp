#include "test_base.h"
#include "models/LogEntry.h"
#include <gtest/gtest.h>

/**
 * @brief Unit tests for LogEntry struct
 *
 * @details Tests validation, copy operations, highlight management,
 * and string handling for log entries.
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
class TestLogEntry : public TestBase {
protected:
    // Helper to create a valid log entry
    LogEntry createValidEntry() {
        return LogEntry(
            1,                          // line_number
            "info",                     // level
            "2026-01-19 10:30:45",  // timestamp
            1234,                       // process_id
            5678,                       // thread_id
            "Network",                   // tag
            "Connection established",        // content
            "[INFO]2026-01-19 10:30:45[1234,5678] tag:Network Connection established" // raw_line
        );
    }
};

// Test: Constructor with valid parameters
TEST_F(TestLogEntry, ConstructorWithValidParameters) {
    LogEntry entry = createValidEntry();

    EXPECT_EQ(entry.line_number, 1);
    EXPECT_EQ(entry.level, "info");
    EXPECT_EQ(entry.timestamp, "2026-01-19 10:30:45");
    EXPECT_EQ(entry.process_id, 1234);
    EXPECT_EQ(entry.thread_id, 5678);
    EXPECT_EQ(entry.tag, "Network");
    EXPECT_EQ(entry.content, "Connection established");
    EXPECT_EQ(entry.raw_line, "[INFO]2026-01-19 10:30:45[1234,5678] tag:Network Connection established");
}

// Test: Constructor converts level to lowercase
TEST_F(TestLogEntry, ConstructorConvertsLevelToLowercase) {
    LogEntry entry(
        1, "INFO", "2026-01-19 10:30:45", 1234, 5678,
        "Network", "Test message", "raw"
    );

    EXPECT_EQ(entry.level, "info");
    EXPECT_NE(entry.level, "INFO");
}

// Test: Default constructor
TEST_F(TestLogEntry, DefaultConstructor) {
    LogEntry entry;

    EXPECT_EQ(entry.line_number, 0);
    EXPECT_EQ(entry.process_id, 0);
    EXPECT_EQ(entry.thread_id, 0);
    EXPECT_TRUE(entry.level.empty());
    EXPECT_TRUE(entry.timestamp.empty());
    EXPECT_TRUE(entry.tag.empty());
    EXPECT_TRUE(entry.content.empty());
    EXPECT_TRUE(entry.raw_line.empty());
}

// Test: isValid returns true for valid entry
TEST_F(TestLogEntry, IsValidReturnsTrueForValidEntry) {
    LogEntry entry = createValidEntry();

    EXPECT_TRUE(entry.isValid());
}

// Test: isValid returns false for negative line number
TEST_F(TestLogEntry, IsValidReturnsFalseForNegativeLineNumber) {
    LogEntry entry(
        -1, "info", "2026-01-19 10:30:45", 1234, 5678,
        "Network", "Test message", "raw"
    );

    EXPECT_FALSE(entry.isValid());
}

// Test: isValid returns false for empty level
TEST_F(TestLogEntry, IsValidReturnsFalseForEmptyLevel) {
    LogEntry entry(
        1, "", "2026-01-19 10:30:45", 1234, 5678,
        "Network", "Test message", "raw"
    );

    EXPECT_FALSE(entry.isValid());
}

// Test: isValid returns false for negative process ID
TEST_F(TestLogEntry, IsValidReturnsFalseForNegativeProcessId) {
    LogEntry entry(
        1, "info", "2026-01-19 10:30:45", -1, 5678,
        "Network", "Test message", "raw"
    );

    EXPECT_FALSE(entry.isValid());
}

// Test: isValid returns false for negative thread ID
TEST_F(TestLogEntry, IsValidReturnsFalseForNegativeThreadId) {
    LogEntry entry(
        1, "info", "2026-01-19 10:30:45", 1234, -1,
        "Network", "Test message", "raw"
    );

    EXPECT_FALSE(entry.isValid());
}

// Test: isValid returns false for empty raw line
TEST_F(TestLogEntry, IsValidReturnsFalseForEmptyRawLine) {
    LogEntry entry(
        1, "info", "2026-01-19 10:30:45", 1234, 5678,
        "Network", "Test message", ""
    );

    EXPECT_FALSE(entry.isValid());
}

// Test: Copy constructor
TEST_F(TestLogEntry, CopyConstructor) {
    LogEntry entry = createValidEntry();
    LogEntry copied(entry);

    EXPECT_EQ(copied.line_number, entry.line_number);
    EXPECT_EQ(copied.level, entry.level);
    EXPECT_EQ(copied.timestamp, entry.timestamp);
    EXPECT_EQ(copied.process_id, entry.process_id);
    EXPECT_EQ(copied.thread_id, entry.thread_id);
    EXPECT_EQ(copied.tag, entry.tag);
    EXPECT_EQ(copied.content, entry.content);
    EXPECT_EQ(copied.raw_line, entry.raw_line);
    EXPECT_EQ(copied.highlights.size(), entry.highlights.size());
}

// Test: Copy assignment
TEST_F(TestLogEntry, CopyAssignment) {
    LogEntry entry = createValidEntry();
    LogEntry copied;
    copied = entry;

    EXPECT_EQ(copied.line_number, entry.line_number);
    EXPECT_EQ(copied.level, entry.level);
    EXPECT_EQ(copied.timestamp, entry.timestamp);
    EXPECT_EQ(copied.process_id, entry.process_id);
    EXPECT_EQ(copied.thread_id, entry.thread_id);
    EXPECT_EQ(copied.tag, entry.tag);
    EXPECT_EQ(copied.content, entry.content);
    EXPECT_EQ(copied.raw_line, entry.raw_line);
}

// Test: Move constructor
TEST_F(TestLogEntry, MoveConstructor) {
    LogEntry entry = createValidEntry();
    size_t highlight_count = entry.highlights.size();
    std::string raw_line_copy = entry.raw_line;

    LogEntry moved(std::move(entry));

    EXPECT_EQ(moved.line_number, 1);
    EXPECT_EQ(moved.level, "info");
    EXPECT_EQ(moved.raw_line, raw_line_copy);
    EXPECT_EQ(moved.highlights.size(), highlight_count);
}

// Test: Move assignment
TEST_F(TestLogEntry, MoveAssignment) {
    LogEntry entry = createValidEntry();
    LogEntry moved;
    moved = std::move(entry);

    EXPECT_EQ(moved.line_number, 1);
    EXPECT_EQ(moved.level, "info");
    EXPECT_TRUE(moved.raw_line.find("tag:Network") != std::string::npos);
}

// Test: getLevelLower returns lowercase level
TEST_F(TestLogEntry, GetLevelLowerReturnsLowercase) {
    LogEntry entry(
        1, "INFO", "2026-01-19 10:30:45", 1234, 5678,
        "Network", "Test message", "raw"
    );

    std::string level_lower = entry.getLevelLower();
    EXPECT_EQ(level_lower, "info");
    EXPECT_NE(level_lower, "INFO");
}

// Test: addHighlight adds highlight match
TEST_F(TestLogEntry, AddHighlightAddsMatch) {
    LogEntry entry = createValidEntry();
    QColor color(255, 0, 0);

    entry.addHighlight(10, 20, color);

    EXPECT_EQ(entry.highlights.size(), 1);
    EXPECT_EQ(entry.highlights[0].start_pos, 10);
    EXPECT_EQ(entry.highlights[0].end_pos, 20);
    EXPECT_EQ(entry.highlights[0].color, color);
}

// Test: addHighlight adds multiple highlights
TEST_F(TestLogEntry, AddHighlightAddsMultipleMatches) {
    LogEntry entry = createValidEntry();
    QColor color1(255, 0, 0);
    QColor color2(0, 255, 0);

    entry.addHighlight(0, 10, color1);
    entry.addHighlight(15, 25, color2);

    EXPECT_EQ(entry.highlights.size(), 2);
    EXPECT_EQ(entry.highlights[0].start_pos, 0);
    EXPECT_EQ(entry.highlights[1].start_pos, 15);
}

// Test: clearHighlights removes all highlights
TEST_F(TestLogEntry, ClearHighlightsRemovesAll) {
    LogEntry entry = createValidEntry();
    QColor color(255, 0, 0);

    entry.addHighlight(0, 10, color);
    entry.addHighlight(15, 25, color);
    EXPECT_EQ(entry.highlights.size(), 2);

    entry.clearHighlights();

    EXPECT_TRUE(entry.highlights.empty());
    EXPECT_FALSE(entry.hasHighlights());
}

// Test: hasHighlights returns true when highlights exist
TEST_F(TestLogEntry, HasHighlightsReturnsTrueWhenHighlightsExist) {
    LogEntry entry = createValidEntry();
    QColor color(255, 0, 0);

    entry.addHighlight(0, 10, color);

    EXPECT_TRUE(entry.hasHighlights());
}

// Test: hasHighlights returns false when no highlights
TEST_F(TestLogEntry, HasHighlightsReturnsFalseWhenNoHighlights) {
    LogEntry entry = createValidEntry();

    EXPECT_FALSE(entry.hasHighlights());
}

// Test: Handles Chinese characters in content
TEST_F(TestLogEntry, HandlesChineseCharacters) {
    LogEntry entry(
        1, "info", "2026-01-19 10:30:45", 1234, 5678,
        "Network", "连接成功", "[INFO]2026-01-19 10:30:45[1234,5678] tag:Network 连接成功"
    );

    EXPECT_TRUE(entry.isValid());
    EXPECT_EQ(entry.content, "连接成功");
    EXPECT_TRUE(entry.content.find("连接") != std::string::npos);
}

// Test: Handles mixed Chinese and English
TEST_F(TestLogEntry, HandlesMixedChineseAndEnglish) {
    LogEntry entry(
        1, "info", "2026-01-19 10:30:45", 1234, 5678,
        "Network", "Connection established 连接成功", "raw"
    );

    EXPECT_TRUE(entry.isValid());
    EXPECT_TRUE(entry.content.find("Connection") != std::string::npos);
    EXPECT_TRUE(entry.content.find("连接") != std::string::npos);
}

// Test: HighlightMatch constructor
TEST_F(TestLogEntry, HighlightMatchConstructor) {
    size_t start = 10;
    size_t end = 20;
    QColor color(255, 0, 0);

    HighlightMatch match(start, end, color);

    EXPECT_EQ(match.start_pos, start);
    EXPECT_EQ(match.end_pos, end);
    EXPECT_EQ(match.color, color);
}

// Test: HighlightMatch with zero-length range
TEST_F(TestLogEntry, HighlightMatchWithZeroLengthRange) {
    size_t pos = 10;
    QColor color(255, 0, 0);

    HighlightMatch match(pos, pos, color);

    EXPECT_EQ(match.start_pos, pos);
    EXPECT_EQ(match.end_pos, pos);
}

// Test: HighlightMatch with large range
TEST_F(TestLogEntry, HighlightMatchWithLargeRange) {
    size_t start = 0;
    size_t end = 10000;
    QColor color(255, 0, 0);

    HighlightMatch match(start, end, color);

    EXPECT_EQ(match.start_pos, start);
    EXPECT_EQ(match.end_pos, end);
}

// Test: Valid entry with zero line number
TEST_F(TestLogEntry, ValidEntryWithZeroLineNumber) {
    LogEntry entry(
        0, "info", "2026-01-19 10:30:45", 1234, 5678,
        "Network", "Test message", "raw"
    );

    EXPECT_TRUE(entry.isValid());
}

// Test: Valid entry with zero process/thread IDs
TEST_F(TestLogEntry, ValidEntryWithZeroProcessThreadIds) {
    LogEntry entry(
        1, "info", "2026-01-19 10:30:45", 0, 0,
        "Network", "Test message", "raw"
    );

    EXPECT_TRUE(entry.isValid());
}

// Test: Valid entry with large line number
TEST_F(TestLogEntry, ValidEntryWithLargeLineNumber) {
    int large_line_number = 1000000;
    LogEntry entry(
        large_line_number, "info", "2026-01-19 10:30:45", 1234, 5678,
        "Network", "Test message", "raw"
    );

    EXPECT_TRUE(entry.isValid());
    EXPECT_EQ(entry.line_number, large_line_number);
}

// Test: Valid entry with empty tag
TEST_F(TestLogEntry, ValidEntryWithEmptyTag) {
    LogEntry entry(
        1, "info", "2026-01-19 10:30:45", 1234, 5678,
        "", "Test message", "raw"
    );

    EXPECT_TRUE(entry.isValid());
    EXPECT_TRUE(entry.tag.empty());
}

// Test: HighlightMatch color persistence
TEST_F(TestLogEntry, HighlightMatchColorPersistence) {
    QColor original_color(255, 128, 64);
    HighlightMatch match(0, 10, original_color);

    // Verify color is copied, not referenced
    EXPECT_EQ(match.color, original_color);
    EXPECT_EQ(match.color.red(), 255);
    EXPECT_EQ(match.color.green(), 128);
    EXPECT_EQ(match.color.blue(), 64);
}
