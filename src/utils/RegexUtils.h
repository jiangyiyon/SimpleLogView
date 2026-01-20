#ifndef REGEXUTILS_H
#define REGEXUTILS_H

#include <QString>
#include <QRegularExpression>
#include <QColor>
#include <vector>
#include <string>
#include <optional>

// Forward declaration
struct HighlightMatch;

/**
 * @brief PCRE regex integration utilities
 *
 * @details Provides PCRE (Perl-Compatible Regular Expression) functionality
 * using Qt's QRegularExpression class.
 *
 * Supports case-insensitive matching, error handling, and highlight match positions.
 *
 * @pattern Strategy (Design Pattern)
 * @role ConcreteStrategy (Strategy pattern participant for search algorithms)
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
class RegexUtils {
public:
    // Match result structure
    struct MatchResult {
        bool has_match;
        QString matched_text;
        int start_pos;
        int end_pos;
        QString error_message;

        MatchResult()
            : has_match(false), start_pos(-1), end_pos(-1) {}

        MatchResult(const QString& text, int start, int end)
            : has_match(true), matched_text(text), start_pos(start), end_pos(end) {}
    };

    // Constructor
    explicit RegexUtils(const QString& pattern = QString(),
                       bool case_sensitive = false);

    // Destructor
    ~RegexUtils() = default;

    // Copy constructor
    RegexUtils(const RegexUtils& other) = default;

    // Copy assignment
    RegexUtils& operator=(const RegexUtils& other) = default;

    // Move constructor
    RegexUtils(RegexUtils&& other) noexcept = default;

    // Move assignment
    RegexUtils& operator=(RegexUtils&& other) noexcept = default;

    /**
     * @brief Set the regex pattern
     *
     * @param pattern The PCRE pattern string
     * @return True if pattern is valid, false otherwise
     */
    bool setPattern(const QString& pattern);

    /**
     * @brief Get the current regex pattern
     *
     * @return The current pattern string
     */
    QString getPattern() const;

    /**
     * @brief Check if the pattern is valid
     *
     * @return True if pattern is valid, false otherwise
     */
    bool isValid() const;

    /**
     * @brief Get the error message if pattern is invalid
     *
     * @return Error message or empty string if valid
     */
    QString getError() const;

    /**
     * @brief Set case sensitivity
     *
     * @param case_sensitive True for case-sensitive matching
     */
    void setCaseSensitive(bool case_sensitive);

    /**
     * @brief Check if matching is case-sensitive
     *
     * @return True if case-sensitive
     */
    bool isCaseSensitive() const;

    /**
     * @brief Match pattern against text
     *
     * @param text The text to search
     * @return MatchResult with match information
     */
    MatchResult match(const QString& text) const;

    /**
     * @brief Find all matches in text
     *
     * @param text The text to search
     * @return Vector of MatchResults
     */
    std::vector<MatchResult> findAll(const QString& text) const;

    /**
     * @brief Generate highlight matches for log entry
     *
     * @param text The text to search
     * @param highlight_color The color for highlighting
     * @return Vector of HighlightMatch objects
     */
    std::vector<HighlightMatch> generateHighlights(
        const QString& text,
        const QColor& highlight_color
    ) const;

    /**
     * @brief Replace all matches in text
     *
     * @param text The text to replace in
     * @param replacement The replacement string
     * @return Text with replacements
     */
    QString replaceAll(const QString& text, const QString& replacement) const;

    /**
     * @brief Optimize the regex pattern for better performance
     *
     * @note Call this after setting the pattern if it will be used frequently
     */
    void optimize();

private:
    QRegularExpression regex_;
    QString pattern_;
    bool case_sensitive_;
};

#endif // REGEXUTILS_H
