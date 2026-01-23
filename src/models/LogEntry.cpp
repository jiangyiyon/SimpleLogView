#include "LogEntry.h"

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
    // Level comparison is case-insensitive, no conversion needed here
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

void LogEntry::addHighlight(size_t start, size_t end, const QColor& color) {
    highlights.emplace_back(start, end, color);
}

void LogEntry::clearHighlights() {
    highlights.clear();
}
