#ifndef WINDOWSETTINGS_H
#define WINDOWSETTINGS_H

#include <QByteArray>
#include <QDataStream>
#include <vector>
#include <string>

/**
 * @brief Window geometry and UI state persistence
 *
 * @details Stores window size, position, column widths, and layout state
 * for restoration between application sessions.
 *
 * @pattern Memento (Design Pattern)
 * @role ConcreteMemento (Memento pattern participant)
 *
 * @note This class is part of the Memento pattern for window state persistence.
 *       Window settings can be serialized/deserialized for QSettings storage.
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
class WindowSettings {
public:
    // Column configuration (for 6-column table)
    struct ColumnConfig {
        int column_index;
        int width;
        bool visible;
        int sort_order;          // -1 = no sort, 0 = asc, 1 = desc

        // Default constructor
        ColumnConfig()
            : column_index(0)
            , width(100)
            , visible(true)
            , sort_order(-1)
        {}

        // Parameterized constructor
        ColumnConfig(int idx, int w, bool vis, int sort)
            : column_index(idx)
            , width(w)
            , visible(vis)
            , sort_order(sort)
        {}

        // Equality operator
        bool operator==(const ColumnConfig& other) const {
            return column_index == other.column_index
                   && width == other.width
                   && visible == other.visible
                   && sort_order == other.sort_order;
        }
    };

    // Window geometry
    QByteArray window_geometry;      // From QWidget::saveGeometry()
    QByteArray window_state;        // From QWidget::saveState()

    // Column configurations (for 6-column table)
    std::vector<ColumnConfig> columns;

    // Splitter state (for draggable panels)
    QByteArray splitter_state;

    // Constructor
    WindowSettings();

    // Destructor
    ~WindowSettings() = default;

    // Copy constructor
    WindowSettings(const WindowSettings& other) = default;

    // Copy assignment
    WindowSettings& operator=(const WindowSettings& other) = default;

    // Move constructor
    WindowSettings(WindowSettings&& other) noexcept = default;

    // Move assignment
    WindowSettings& operator=(WindowSettings&& other) noexcept = default;

    // Serialization (for QSettings)
    QByteArray serialize() const;
    static WindowSettings deserialize(const QByteArray& data);

    // Validation
    bool isValid() const;

    // Initialize with default values
    void initializeDefaults();

    // Get column config by index
    ColumnConfig getColumnConfig(int index) const;

    // Set column config
    void setColumnConfig(const ColumnConfig& config);

    // Get sort order by column index
    int getSortOrder(int column_index) const;

    // Set sort order for column
    void setSortOrder(int column_index, int sort_order);

private:
    // Helper to validate column config
    static bool isColumnConfigValid(const ColumnConfig& config);

    // Stream operators for serialization
    friend QDataStream& operator<<(QDataStream& stream, const WindowSettings& settings);
    friend QDataStream& operator>>(QDataStream& stream, WindowSettings& settings);

    friend QDataStream& operator<<(QDataStream& stream, const ColumnConfig& config);
    friend QDataStream& operator>>(QDataStream& stream, ColumnConfig& config);
};

#endif // WINDOWSETTINGS_H
