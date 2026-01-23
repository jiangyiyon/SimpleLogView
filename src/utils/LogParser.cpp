#include "LogParser.h"
#include <QRegularExpressionMatch>
#include <algorithm>
#include <cctype>

LogParser::ParseResult LogParser::parseLine(const QString& line, int line_number) {
    // Extract all fields using a single regex pattern
    // Format: [LEVEL]TIME[PID,TID] tag:TAG MESSAGE
    static const QRegularExpression pattern(
        R"(^\[([A-Za-z]+)\](.+?)\[(\d+),(\d+)\]\s*tag:([^\s]+)\s*(.*)$)"
    );

    QRegularExpressionMatch match = pattern.match(line);

    if (!match.hasMatch()) {
        return ParseResult(LogEntry(), false, "Invalid log format");
    }

    // Extract all fields at once
    QString level = match.captured(1).toLower();  // Convert to lowercase
    QString timestamp = match.captured(2);
    QString pid_str = match.captured(3);
    QString tid_str = match.captured(4);
    QString tag = match.captured(5);
    QString content = match.captured(6);

    // Validate extracted fields
    if (level.isEmpty()) {
        return ParseResult(LogEntry(), false, "Missing or empty log level");
    }

    if (timestamp.isEmpty()) {
        return ParseResult(LogEntry(), false, "Missing or empty timestamp");
    }

    bool pid_ok, tid_ok;
    int pid = pid_str.toInt(&pid_ok);
    int tid = tid_str.toInt(&tid_ok);

    if (!pid_ok || !tid_ok) {
        return ParseResult(LogEntry(), false, "Invalid process/thread IDs");
    }

    // Create LogEntry
    LogEntry entry(
        line_number,
        level.toStdString(),
        timestamp.toStdString(),
        pid,
        tid,
        tag.toStdString(),
        content.toStdString(),
        line.toStdString()
    );

    return ParseResult(entry, true);
}

std::vector<LogParser::ParseResult> LogParser::parseLines(
    const std::vector<QString>& lines,
    int start_line_number
) {
    std::vector<ParseResult> results;
    results.reserve(lines.size());

    for (size_t i = 0; i < lines.size(); ++i) {
        int line_num = start_line_number + static_cast<int>(i);
        results.push_back(parseLine(lines[i], line_num));
    }

    return results;
}

bool LogParser::isValidFormat(const QString& line) const {
    // Use the same regex pattern as parseLine to validate format
    static const QRegularExpression pattern(
        R"(^\[([A-Za-z]+)\](.+?)\[(\d+),(\d+)\]\s*tag:([^\s]+)\s*(.*)$)"
    );
    return pattern.match(line).hasMatch();
}
