#include "ParsedLogData.h"
#include "LogFilterCriteria.h"
#include <algorithm>

ParsedLogData::ParsedLogData(QObject* parent)
    : QObject(parent)
    , file_size(0)
    , total_lines_parsed(0)
    , valid_entries(0)
    , malformed_lines(0)
    , parse_time_ms(0)
{
}

size_t ParsedLogData::entryCount() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return entries_.size();
}

const LogEntry* ParsedLogData::entryAt(size_t index) const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (index >= entries_.size()) {
        return nullptr;
    }
    return &entries_[index];
}

void ParsedLogData::addEntry(const LogEntry& entry) {
    {
        std::lock_guard<std::mutex> lock(mutex_);

        if (!entry.isValid()) {
            ++malformed_lines;
            return;
        }

        entries_.push_back(entry);
        ++valid_entries;
        ++total_lines_parsed;

        // Update detected levels/tags (set automatically ensures uniqueness)
        detected_levels.insert(entry.level);

        if (!entry.tag.empty()) {
            detected_tags.insert(entry.tag);
        }
    }

    emit dataChanged();
}

void ParsedLogData::clear() {
    {
        std::lock_guard<std::mutex> lock(mutex_);

        entries_.clear();
        filtered_indices.clear();
        detected_levels.clear();
        detected_tags.clear();

        file_path.clear();
        file_size = 0;
        total_lines_parsed = 0;
        valid_entries = 0;
        malformed_lines = 0;
        parse_time_ms = 0;
    }

    emit dataChanged();
}

void ParsedLogData::applyFilter(const LogFilterCriteria& filter) {
    size_t match_count = 0;

    {
        std::lock_guard<std::mutex> lock(mutex_);

        filtered_indices.clear();
        filtered_indices.reserve(entries_.size());

        // Clear existing highlights
        for (auto& entry : entries_) {
            entry.clearHighlights();
        }

        for (size_t i = 0; i < entries_.size(); ++i) {
            if (filter.matches(entries_[i])) {
                filtered_indices.push_back(i);

                // Add regex highlights if regex filter is enabled
                if (filter.regex_filter_enabled) {
                    QRegularExpression regex = filter.getCompiledRegex();
                    if (regex.isValid()) {
                        QString content_text = QString::fromStdString(entries_[i].content);

                        QRegularExpressionMatchIterator it = regex.globalMatch(content_text);
                        while (it.hasNext()) {
                            QRegularExpressionMatch match = it.next();
                            entries_[i].addHighlight(
                                static_cast<size_t>(match.capturedStart()),
                                static_cast<size_t>(match.capturedEnd()),
                                filter.regex_highlight_color
                            );
                        }
                    }
                }
            }
        }

        match_count = filtered_indices.size();
    }

    emit filterApplied(match_count);
}

size_t ParsedLogData::getFilteredCount() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return filtered_indices.size();
}

const std::vector<size_t>& ParsedLogData::getFilteredIndices() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return filtered_indices;
}

const std::unordered_set<std::string>& ParsedLogData::getDetectedLevels() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return detected_levels;
}

const std::unordered_set<std::string>& ParsedLogData::getDetectedTags() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return detected_tags;
}

std::string ParsedLogData::getFilePath() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return file_path;
}

std::uintmax_t ParsedLogData::getFileSize() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return file_size;
}

size_t ParsedLogData::getTotalLinesParsed() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return total_lines_parsed;
}

size_t ParsedLogData::getValidEntries() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return valid_entries;
}

size_t ParsedLogData::getMalformedLines() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return malformed_lines;
}

std::uintmax_t ParsedLogData::getParseTimeMs() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return parse_time_ms;
}

void ParsedLogData::setFilePath(const std::string& path) {
    std::lock_guard<std::mutex> lock(mutex_);
    file_path = path;
}

void ParsedLogData::setFileSize(std::uintmax_t size) {
    std::lock_guard<std::mutex> lock(mutex_);
    file_size = size;
}

void ParsedLogData::setTotalLinesParsed(size_t count) {
    std::lock_guard<std::mutex> lock(mutex_);
    total_lines_parsed = count;
}

void ParsedLogData::setValidEntries(size_t count) {
    std::lock_guard<std::mutex> lock(mutex_);
    valid_entries = count;
}

void ParsedLogData::setMalformedLines(size_t count) {
    std::lock_guard<std::mutex> lock(mutex_);
    malformed_lines = count;
}

void ParsedLogData::setParseTimeMs(std::uintmax_t time_ms) {
    std::lock_guard<std::mutex> lock(mutex_);
    parse_time_ms = time_ms;
}
