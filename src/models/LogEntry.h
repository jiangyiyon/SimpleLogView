#ifndef LOGENTRY_H
#define LOGENTRY_H

#include <string>
#include <vector>
#include <QColor>

/**
 * @brief Represents a regex match highlight position
 *
 * @details Used for highlighting matched text in log entries
 *
 * @pattern None (Data entity)
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
struct HighlightMatch {
    size_t start_pos;
    size_t end_pos;
    QColor color;              // Qt color for highlighting

    HighlightMatch(size_t start, size_t end, const QColor& c)
        : start_pos(start), end_pos(end), color(c) {}
};

/**
 * @brief Represents a single log entry with parsed fields
 *
 * @details Contains all metadata extracted from a log line:
 * - Log level (info, debug, warning, error, etc.)
 * - Timestamp for chronological ordering
 * - Process ID and thread ID for source identification
 * - Tag for component categorization
 * - Raw content for display and searching
 *
 * @pattern None (Data entity)
 * @role ConcreteSubject (Observer pattern participant)
 *
 * @note Follows Google C++ Style Guide naming conventions
 * @note Uses std::string for storage, QString for Qt integration
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
struct LogEntry {
    // Core fields (from log format: [LEVEL]TIME[PID,TID] tag:TAG MESSAGE)
    int line_number;
    std::string level;          // Case-insensitive, e.g., "info", "debug", "warning", "error"
    std::string timestamp;     // ISO 8601 format or similar
    int process_id;            // Process identifier from [PID,TID]
    int thread_id;             // Thread identifier from [PID,TID]
    std::string tag;           // Extracted from "tag:" prefix
    std::string content;       // Full message content after tag

    // Raw data (for copy functionality)
    std::string raw_line;     // Original line for clipboard copy

    // Highlighting metadata (for regex matches)
    std::vector<HighlightMatch> highlights;

    // Constructor
    LogEntry(
        int ln,
        std::string_view lvl,
        std::string_view ts,
        int pid,
        int tid,
        std::string_view tg,
        std::string_view msg,
        std::string_view raw
    );

    // Default constructor for containers
    LogEntry()
        : line_number(0)
        , process_id(0)
        , thread_id(0)
    {}

    // Copy constructor
    LogEntry(const LogEntry& other) = default;

    // Copy assignment
    LogEntry& operator=(const LogEntry& other) = default;

    // Move constructor
    LogEntry(LogEntry&& other) noexcept = default;

    // Move assignment
    LogEntry& operator=(LogEntry&& other) noexcept = default;

    // Destructor
    ~LogEntry() = default;

    // Validation
    bool isValid() const;

    // Get level in lowercase for case-insensitive comparison
    std::string getLevelLower() const;

    // Add highlight match
    void addHighlight(size_t start, size_t end, const QColor& color);

    // Clear all highlights
    void clearHighlights();

    // Check if has highlights
    bool hasHighlights() const { return !highlights.empty(); }
};

#endif // LOGENTRY_H
