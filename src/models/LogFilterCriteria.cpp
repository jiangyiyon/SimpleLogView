#include "LogFilterCriteria.h"
#include "LogEntry.h"
#include <algorithm>
#include <cctype>

LogFilterCriteria::LogFilterCriteria()
    : level_filter_enabled(false)
    , tag_filter_enabled(false)
    , regex_filter_enabled(false)
    , regex_case_sensitive(false)
    , regex_highlight_color(255, 255, 0) // Yellow default
    , logic(CombinationLogic::AND)
{
}

bool LogFilterCriteria::isValid() const {
    // Validation rules:
    // - If regex filter enabled, pattern must be valid PCRE
    // - All selected_levels must be lowercase

    if (regex_filter_enabled) {
        QRegularExpression regex(regex_pattern);
        if (!regex.isValid()) {
            return false;
        }
    }

    return true;
}

QString LogFilterCriteria::validationError() const {
    if (regex_filter_enabled) {
        QRegularExpression regex(regex_pattern);
        if (!regex.isValid()) {
            return QString("Invalid regular expression: %1").arg(regex.errorString());
        }
    }

    return QString();
}

bool LogFilterCriteria::matches(const LogEntry& entry) const {
    // AND logic: all enabled filters must match
    if (level_filter_enabled && !matchesLevel(entry)) {
        return false;
    }

    if (tag_filter_enabled && !matchesTag(entry)) {
        return false;
    }

    if (regex_filter_enabled && !matchesRegex(entry)) {
        return false;
    }

    return true;
}

bool LogFilterCriteria::operator==(const LogFilterCriteria& other) const {
    return selected_levels == other.selected_levels
           && level_filter_enabled == other.level_filter_enabled
           && selected_tags == other.selected_tags
           && tag_filter_enabled == other.tag_filter_enabled
           && regex_pattern == other.regex_pattern
           && regex_filter_enabled == other.regex_filter_enabled
           && regex_case_sensitive == other.regex_case_sensitive
           && regex_highlight_color == other.regex_highlight_color
           && logic == other.logic;
}

bool LogFilterCriteria::operator!=(const LogFilterCriteria& other) const {
    return !(*this == other);
}

void LogFilterCriteria::reset() {
    selected_levels.clear();
    selected_tags.clear();
    regex_pattern.clear();

    level_filter_enabled = false;
    tag_filter_enabled = false;
    regex_filter_enabled = false;
    regex_case_sensitive = false;
    regex_highlight_color = QColor(255, 255, 0); // Yellow default
    logic = CombinationLogic::AND;
}

QRegularExpression LogFilterCriteria::getCompiledRegex() const {
    QRegularExpression::PatternOptions options = QRegularExpression::NoPatternOption;

    if (!regex_case_sensitive) {
        options |= QRegularExpression::CaseInsensitiveOption;
    }

    QRegularExpression regex(regex_pattern, options);
    return regex;
}

bool LogFilterCriteria::matchesLevel(const LogEntry& entry) const {
    if (selected_levels.empty()) {
        return true; // No level filter
    }

    std::string entry_level_lower = entry.getLevelLower();

    // Check if entry level is in selected levels
    // selected_levels may be uppercase (from ToolbarView), so convert both to lowercase for comparison
    for (const auto& level : selected_levels) {
        std::string selected_level_lower = level;
        std::transform(selected_level_lower.begin(), selected_level_lower.end(),
                     selected_level_lower.begin(),
                     ::tolower);

        if (entry_level_lower == selected_level_lower) {
            return true;
        }
    }

    return false;
}

bool LogFilterCriteria::matchesTag(const LogEntry& entry) const {
    if (selected_tags.empty()) {
        return true; // No tag filter
    }

    // Check if entry tag is in selected tags (exact match)
    for (const auto& tag : selected_tags) {
        if (entry.tag == tag) {
            return true;
        }
    }

    return false;
}

bool LogFilterCriteria::matchesRegex(const LogEntry& entry) const {
    if (!regex_filter_enabled || regex_pattern.isEmpty()) {
        return true; // No regex filter
    }

    QRegularExpression regex = getCompiledRegex();
    if (!regex.isValid()) {
        return false;
    }

    // Search in both tag and content
    QString search_text = QString::fromStdString(entry.tag + " " + entry.content);
    QRegularExpressionMatch match = regex.match(search_text);

    return match.hasMatch();
}

std::vector<LogFilterCriteria::RegexMatch> LogFilterCriteria::getRegexMatches(const LogEntry& entry) const {
    std::vector<RegexMatch> matches;

    if (!regex_filter_enabled || regex_pattern.isEmpty()) {
        return matches;
    }

    QRegularExpression regex = getCompiledRegex();
    if (!regex.isValid()) {
        return matches;
    }

    // Search in both tag and content
    QString search_text = QString::fromStdString(entry.tag + " " + entry.content);

    QRegularExpressionMatchIterator it = regex.globalMatch(search_text);
    while (it.hasNext()) {
        QRegularExpressionMatch match = it.next();
        RegexMatch regex_match;
        regex_match.start_pos = static_cast<size_t>(match.capturedStart());
        regex_match.end_pos = static_cast<size_t>(match.capturedEnd());
        regex_match.matched_text = match.captured();
        matches.push_back(regex_match);
    }

    return matches;
}
