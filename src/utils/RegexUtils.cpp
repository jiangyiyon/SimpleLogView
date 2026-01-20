#include "RegexUtils.h"
#include "LogEntry.h"
#include <QRegularExpressionMatch>
#include <QRegularExpressionMatchIterator>
#include <algorithm>

RegexUtils::RegexUtils(const QString& pattern, bool case_sensitive)
    : pattern_(pattern)
    , case_sensitive_(case_sensitive)
{
    if (!pattern_.isEmpty()) {
        setPattern(pattern_);
    }
}

bool RegexUtils::setPattern(const QString& pattern) {
    pattern_ = pattern;

    QRegularExpression::PatternOptions options = QRegularExpression::NoPatternOption;

    if (!case_sensitive_) {
        options |= QRegularExpression::CaseInsensitiveOption;
    }

    QRegularExpression new_regex(pattern_, options);

    if (!new_regex.isValid()) {
        return false;
    }

    regex_ = new_regex;
    return true;
}

QString RegexUtils::getPattern() const {
    return pattern_;
}

bool RegexUtils::isValid() const {
    return regex_.isValid();
}

QString RegexUtils::getError() const {
    if (!regex_.isValid()) {
        return regex_.errorString();
    }
    return QString();
}

void RegexUtils::setCaseSensitive(bool case_sensitive) {
    case_sensitive_ = case_sensitive;

    // Rebuild regex with new case sensitivity
    if (!pattern_.isEmpty()) {
        setPattern(pattern_);
    }
}

bool RegexUtils::isCaseSensitive() const {
    return case_sensitive_;
}

RegexUtils::MatchResult RegexUtils::match(const QString& text) const {
    if (!isValid()) {
        MatchResult result;
        result.error_message = getError();
        return result;
    }

    QRegularExpressionMatch match = regex_.match(text);

    if (match.hasMatch()) {
        return MatchResult(
            match.captured(0),
            match.capturedStart(0),
            match.capturedEnd(0)
        );
    }

    return MatchResult();
}

std::vector<RegexUtils::MatchResult> RegexUtils::findAll(const QString& text) const {
    std::vector<MatchResult> results;

    if (!isValid()) {
        return results;
    }

    QRegularExpressionMatchIterator it = regex_.globalMatch(text);

    while (it.hasNext()) {
        QRegularExpressionMatch match = it.next();

        results.emplace_back(
            match.captured(0),
            match.capturedStart(0),
            match.capturedEnd(0)
        );
    }

    return results;
}

std::vector<HighlightMatch> RegexUtils::generateHighlights(
    const QString& text,
    const QColor& highlight_color
) const {
    std::vector<HighlightMatch> highlights;

    if (!isValid()) {
        return highlights;
    }

    std::vector<MatchResult> matches = findAll(text);

    for (const auto& match : matches) {
        highlights.emplace_back(
            static_cast<size_t>(match.start_pos),
            static_cast<size_t>(match.end_pos),
            highlight_color
        );
    }

    return highlights;
}

QString RegexUtils::replaceAll(const QString& text, const QString& replacement) const {
    if (!isValid()) {
        return text;
    }

    QString result = text;
    result.replace(regex_, replacement);
    return result;
}

void RegexUtils::optimize() {
    if (isValid()) {
        regex_.optimize();
    }
}
