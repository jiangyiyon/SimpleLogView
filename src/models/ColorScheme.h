#ifndef COLORSCHEME_H
#define COLORSCHEME_H

#include <QColor>
#include <QByteArray>
#include <QDataStream>

/**
 * @brief Color configuration for log display
 *
 * @details Maps log levels and UI elements to Qt QColor values.
 * Supports custom user-defined colors with defaults.
 *
 * @pattern Memento (Design Pattern)
 * @role ConcreteMemento (Memento pattern participant)
 *
 * @note This class is part of the Memento pattern for window state persistence.
 *       Colors can be serialized/deserialized for QSettings storage.
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
class ColorScheme {
public:
    // Default colors (per constitution requirements)
    static constexpr QColor DEFAULT_INFO_COLOR = QColor(0, 128, 0);      // Green
    static constexpr QColor DEFAULT_DEBUG_COLOR = QColor(100, 100, 100);   // Gray
    static constexpr QColor DEFAULT_WARNING_COLOR = QColor(255, 165, 0);  // Orange
    static constexpr QColor DEFAULT_ERROR_COLOR = QColor(220, 20, 60);     // Red
    static constexpr QColor DEFAULT_REGEX_HIGHLIGHT = QColor(255, 255, 0); // Yellow

    // Log level colors
    QColor info_color;
    QColor debug_color;
    QColor warning_color;
    QColor error_color;
    QColor custom_level_color;  // For user-defined levels

    // Regex highlighting
    QColor regex_match_color;

    // UI colors
    QColor background_color;
    QColor text_color;
    QColor selection_color;

    // Constructor
    ColorScheme();

    // Destructor
    ~ColorScheme() = default;

    // Copy constructor
    ColorScheme(const ColorScheme& other) = default;

    // Copy assignment
    ColorScheme& operator=(const ColorScheme& other) = default;

    // Move constructor
    ColorScheme(ColorScheme&& other) noexcept = default;

    // Move assignment
    ColorScheme& operator=(ColorScheme&& other) noexcept = default;

    // Serialization (for QSettings)
    QByteArray serialize() const;
    static ColorScheme deserialize(const QByteArray& data);

    // Reset to defaults
    void resetToDefaults();

    // Validation
    bool isValid() const;

    // Get color for log level
    QColor getLevelColor(const QString& level) const;

    // Set color for log level
    void setLevelColor(const QString& level, const QColor& color);

private:
    // Helper to check if color is valid
    static bool isColorValid(const QColor& color);

    // Stream operators for serialization
    friend QDataStream& operator<<(QDataStream& stream, const ColorScheme& scheme);
    friend QDataStream& operator>>(QDataStream& stream, ColorScheme& scheme);
};

#endif // COLORSCHEME_H
