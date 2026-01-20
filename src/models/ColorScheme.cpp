#include "ColorScheme.h"

#include <QDataStream>  
#include <QIODevice>  

#include <algorithm>

ColorScheme::ColorScheme()
    : info_color(DEFAULT_INFO_COLOR)
    , debug_color(DEFAULT_DEBUG_COLOR)
    , warning_color(DEFAULT_WARNING_COLOR)
    , error_color(DEFAULT_ERROR_COLOR)
    , custom_level_color(0, 0, 0) // Black default for custom
    , regex_match_color(DEFAULT_REGEX_HIGHLIGHT)
    , background_color(255, 255, 255) // White
    , text_color(0, 0, 0) // Black
    , selection_color(51, 153, 255) // Blue
{
}

QByteArray ColorScheme::serialize() const {
    QByteArray data;
    QDataStream stream(&data, QIODevice::WriteOnly);

    stream << info_color;
    stream << debug_color;
    stream << warning_color;
    stream << error_color;
    stream << custom_level_color;
    stream << regex_match_color;
    stream << background_color;
    stream << text_color;
    stream << selection_color;

    return data;
}

ColorScheme ColorScheme::deserialize(const QByteArray& data) {
    ColorScheme scheme;
    QDataStream stream(data);

    stream >> scheme.info_color;
    stream >> scheme.debug_color;
    stream >> scheme.warning_color;
    stream >> scheme.error_color;
    stream >> scheme.custom_level_color;
    stream >> scheme.regex_match_color;
    stream >> scheme.background_color;
    stream >> scheme.text_color;
    stream >> scheme.selection_color;

    return scheme;
}

void ColorScheme::resetToDefaults() {
    info_color = DEFAULT_INFO_COLOR;
    debug_color = DEFAULT_DEBUG_COLOR;
    warning_color = DEFAULT_WARNING_COLOR;
    error_color = DEFAULT_ERROR_COLOR;
    custom_level_color = QColor(0, 0, 0);
    regex_match_color = DEFAULT_REGEX_HIGHLIGHT;
    background_color = QColor(255, 255, 255);
    text_color = QColor(0, 0, 0);
    selection_color = QColor(51, 153, 255);
}

bool ColorScheme::isValid() const {
    return isColorValid(info_color)
           && isColorValid(debug_color)
           && isColorValid(warning_color)
           && isColorValid(error_color)
           && isColorValid(custom_level_color)
           && isColorValid(regex_match_color)
           && isColorValid(background_color)
           && isColorValid(text_color)
           && isColorValid(selection_color);
}

QColor ColorScheme::getLevelColor(const QString& level) const {
    QString level_lower = level.toLower();

    if (level_lower == "info") {
        return info_color;
    } else if (level_lower == "debug") {
        return debug_color;
    } else if (level_lower == "warning" || level_lower == "warn") {
        return warning_color;
    } else if (level_lower == "error" || level_lower == "fatal") {
        return error_color;
    } else {
        return custom_level_color;
    }
}

void ColorScheme::setLevelColor(const QString& level, const QColor& color) {
    QString level_lower = level.toLower();

    if (level_lower == "info") {
        info_color = color;
    } else if (level_lower == "debug") {
        debug_color = color;
    } else if (level_lower == "warning" || level_lower == "warn") {
        warning_color = color;
    } else if (level_lower == "error" || level_lower == "fatal") {
        error_color = color;
    } else {
        custom_level_color = color;
    }
}

bool ColorScheme::isColorValid(const QColor& color) {
    return color.isValid() && color.alpha() > 0;
}

// Stream operators for serialization
QDataStream& operator<<(QDataStream& stream, const ColorScheme& scheme) {
    stream << scheme.info_color;
    stream << scheme.debug_color;
    stream << scheme.warning_color;
    stream << scheme.error_color;
    stream << scheme.custom_level_color;
    stream << scheme.regex_match_color;
    stream << scheme.background_color;
    stream << scheme.text_color;
    stream << scheme.selection_color;
    return stream;
}

QDataStream& operator>>(QDataStream& stream, ColorScheme& scheme) {
    stream >> scheme.info_color;
    stream >> scheme.debug_color;
    stream >> scheme.warning_color;
    stream >> scheme.error_color;
    stream >> scheme.custom_level_color;
    stream >> scheme.regex_match_color;
    stream >> scheme.background_color;
    stream >> scheme.text_color;
    stream >> scheme.selection_color;
    return stream;
}
