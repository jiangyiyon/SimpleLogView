#include "LogEntry.h"
#include <algorithm>
#include <cctype>

LogEntry::LogEntry(
    int ln,
    std::string_view lvl,
    std::string_view ts,
    int pid,
    int tid,
    std::string_view tg,
    std::string_view msg,
    std::string_view raw
)
    : line_number(ln)
    , level(lvl)
    , timestamp(ts)
    , process_id(pid)
    , thread_id(tid)
    , tag(tg)
    , content(msg)
    , raw_line(raw)
{
    // Convert level to lowercase for case-insensitive comparison
    std::transform(level.begin(), level.end(), level.begin(),
                 [](unsigned char c) { return std::tolower(c); });
}

bool LogEntry::isValid() const {
    // Validation rules:
    // - line_number must be positive (≥ 0)
    // - level must be non-empty
    // - process_id and thread_id must be non-negative (≥ 0)
    // - raw_line must be non-empty

    return line_number >= 0
           && !level.empty()
           && process_id >= 0
           && thread_id >= 0
           && !raw_line.empty();
}

std::string LogEntry::getLevelLower() const {
    return level; // Already lowercase from constructor
}

void LogEntry::addHighlight(size_t start, size_t end, const QColor& color) {
    highlights.emplace_back(start, end, color);
}

void LogEntry::clearHighlights() {
    highlights.clear();
}
