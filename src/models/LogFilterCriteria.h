#ifndef LOGFILTERCRITERIA_H
#define LOGFILTERCRITERIA_H

#include <QString>
#include <QColor>
#include <vector>
#include <string>
#include <QRegularExpression>

// Forward declaration
struct LogEntry;

/**
 * @brief Defines filter criteria for log entries
 *
 * @details Supports level filtering, tag filtering, and regex pattern matching.
 * Filters can be combined using Composite pattern for AND logic.
 *
 * @pattern Strategy (Design Pattern)
 * @role ConcreteStrategy (Strategy pattern participant)
 *
 * @note Filter combinations use AND logic only (all filters must match),
 *       OR logic is not supported per spec requirement.
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
class LogFilterCriteria {
public:
    // Combination logic
    enum class CombinationLogic {
        AND   // All filters must match (only AND logic supported per spec)
    };

    // Level filtering
    std::vector<std::string> selected_levels;  // All levels to show (empty = all)
    bool level_filter_enabled;

    // Tag filtering
    std::vector<std::string> selected_tags;    // All tags to show (empty = all)
    bool tag_filter_enabled;

    // Regex filtering
    QString regex_pattern;
    bool regex_filter_enabled;
    bool regex_case_sensitive;
    QColor regex_highlight_color;

    // Combination logic
    CombinationLogic logic;

    // Constructor
    LogFilterCriteria();

    // Destructor
    ~LogFilterCriteria() = default;

    // Copy constructor
    LogFilterCriteria(const LogFilterCriteria& other) = default;

    // Copy assignment
    LogFilterCriteria& operator=(const LogFilterCriteria& other) = default;

    // Move constructor
    LogFilterCriteria(LogFilterCriteria&& other) noexcept = default;

    // Move assignment
    LogFilterCriteria& operator=(LogFilterCriteria&& other) noexcept = default;

    // Validation
    bool isValid() const;
    QString validationError() const;

    // Matching interface
    bool matches(const LogEntry& entry) const;

    // Get regex matches for highlighting
    struct RegexMatch {
        size_t start_pos;
        size_t end_pos;
        QString matched_text;
    };
    std::vector<RegexMatch> getRegexMatches(const LogEntry& entry) const;

    // Operator overloads for composite pattern
    bool operator==(const LogFilterCriteria& other) const;
    bool operator!=(const LogFilterCriteria& other) const;

    // Reset to defaults
    void reset();

    // Get regex pattern (compiled)
    QRegularExpression getCompiledRegex() const;

private:
    // Helper methods
    bool matchesLevel(const LogEntry& entry) const;
    bool matchesTag(const LogEntry& entry) const;
    bool matchesRegex(const LogEntry& entry) const;
};

#endif // LOGFILTERCRITERIA_H
