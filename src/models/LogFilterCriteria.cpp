#include "LogFilterCriteria.h"
#include "LogEntry.h"

// Cross-platform case-insensitive string comparison
#ifdef _WIN32
#define STRCASECMP _stricmp
#else
#define STRCASECMP strcasecmp
#endif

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
        const QRegularExpression& regex = getCompiledRegex();
        if (!regex.isValid()) {
            return false;
        }
    }

    return true;
}

QString LogFilterCriteria::validationError() const {
    if (regex_filter_enabled) {
        const QRegularExpression& regex = getCompiledRegex();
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

    // Reset regex cache
    regex_valid_ = false;
    cached_regex_ = QRegularExpression();
}

const QRegularExpression& LogFilterCriteria::getCompiledRegex() const {
    // Return cached regex if valid and pattern hasn't changed
    if (regex_valid_ && cached_regex_.pattern() == regex_pattern) {
        return cached_regex_;
    }

    // Compile new regex and cache it
    QRegularExpression::PatternOptions options = QRegularExpression::NoPatternOption;

    if (!regex_case_sensitive) {
        options |= QRegularExpression::CaseInsensitiveOption;
    }

    cached_regex_ = QRegularExpression(regex_pattern, options);
    regex_valid_ = cached_regex_.isValid();
    return cached_regex_;
}

bool LogFilterCriteria::matchesLevel(const LogEntry& entry) const {
    if (selected_levels.empty()) {
        return true; // No level filter
    }

    // Check if entry level is in selected levels using case-insensitive comparison
    for (const auto& level : selected_levels) {
        if (STRCASECMP(entry.level.c_str(), level.c_str()) == 0) {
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

    if (!getCompiledRegex().isValid()) {
        return false;
    }

    // Search in both tag and content
    QString search_text = QString::fromStdString(entry.tag + " " + entry.content);
    QRegularExpressionMatch match = getCompiledRegex().match(search_text);

    return match.hasMatch();
}
