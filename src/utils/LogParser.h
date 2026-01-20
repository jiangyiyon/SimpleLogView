#ifndef LOGPARSER_H
#define LOGPARSER_H

#include "LogEntry.h"
#include <QString>
#include <QRegularExpression>
#include <string>
#include <vector>
#include <optional>

/**
 * @brief Parses log entries from log file format
 *
 * @details Implements parsing for log format:
 * [LEVEL]TIME[PID,TID] tag:TAG MESSAGE
 *
 * Supports UTF-8 encoding and handles malformed lines gracefully.
 *
 * @pattern None (Utility class)
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
class LogParser {
public:
    // Parse result structure
    struct ParseResult {
        LogEntry entry;
        bool success;
        QString error_message;

        ParseResult(const LogEntry& e, bool s, const QString& err = QString())
            : entry(e), success(s), error_message(err) {}

        ParseResult()
            : success(false) {}
    };

    // Constructor
    LogParser() = default;

    // Destructor
    ~LogParser() = default;

    /**
     * @brief Parse a single log line
     *
     * @param line The log line to parse
     * @param line_number The line number in the file
     * @return ParseResult containing the parsed entry or error information
     *
     * @note Malformed lines are skipped per spec requirement FR-006
     */
    ParseResult parseLine(const QString& line, int line_number);

    /**
     * @brief Parse multiple log lines
     *
     * @param lines Vector of log lines to parse
     * @param start_line_number Starting line number
     * @return Vector of ParseResults
     */
    std::vector<ParseResult> parseLines(const std::vector<QString>& lines, int start_line_number = 0);

    /**
     * @brief Check if a line matches expected log format
     *
     * @param line The log line to check
     * @return True if line matches format, false otherwise
     */
    bool isValidFormat(const QString& line) const;
};

#endif // LOGPARSER_H
