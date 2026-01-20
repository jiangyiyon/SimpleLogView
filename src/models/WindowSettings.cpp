#include "WindowSettings.h"
#include <QIODevice>

WindowSettings::WindowSettings() {
    initializeDefaults();
}

QByteArray WindowSettings::serialize() const {
    QByteArray data;
    QDataStream stream(&data, QIODevice::WriteOnly);

    stream << window_geometry;
    stream << window_state;
    stream << static_cast<int>(columns.size());

    for (const auto& column : columns) {
        stream << column.column_index;
        stream << column.width;
        stream << column.visible;
        stream << column.sort_order;
    }

    stream << splitter_state;

    return data;
}

WindowSettings WindowSettings::deserialize(const QByteArray& data) {
    WindowSettings settings;
    QDataStream stream(data);

    stream >> settings.window_geometry;
    stream >> settings.window_state;

    int column_count;
    stream >> column_count;

    settings.columns.clear();
    settings.columns.reserve(column_count);

    for (int i = 0; i < column_count; ++i) {
        ColumnConfig config;
        stream >> config.column_index;
        stream >> config.width;
        stream >> config.visible;
        stream >> config.sort_order;

        if (isColumnConfigValid(config)) {
            settings.columns.push_back(config);
        }
    }

    stream >> settings.splitter_state;

    return settings;
}

bool WindowSettings::isValid() const {
    // Validation rules:
    // - window_geometry must be non-empty and valid QByteArray
    // - columns must contain exactly 6 configurations (one per table column)
    // - Each column.width must be positive (> 0 pixels)
    // - column.visible must be boolean
    // - column.sort_order must be in range [-1, 1]

    if (window_geometry.isEmpty()) {
        return false;
    }

    if (columns.size() != 6) {
        return false;
    }

    for (const auto& column : columns) {
        if (!isColumnConfigValid(column)) {
            return false;
        }
    }

    return true;
}

void WindowSettings::initializeDefaults() {
    window_geometry.clear();
    window_state.clear();
    splitter_state.clear();

    columns.clear();
    columns.reserve(6);

    // Default 6-column configuration (level, time, process ID, thread ID, tag, content)
    columns.emplace_back(0, 80, true, -1);   // level
    columns.emplace_back(1, 150, true, -1);  // time
    columns.emplace_back(2, 80, true, -1);    // process ID
    columns.emplace_back(3, 80, true, -1);    // thread ID
    columns.emplace_back(4, 100, true, -1);   // tag
    columns.emplace_back(5, 500, true, -1);   // content (larger)
}

WindowSettings::ColumnConfig WindowSettings::getColumnConfig(int index) const {
    for (const auto& column : columns) {
        if (column.column_index == index) {
            return column;
        }
    }

    // Return default config if not found
    return ColumnConfig(index, 100, true, -1);
}

void WindowSettings::setColumnConfig(const ColumnConfig& config) {
    if (!isColumnConfigValid(config)) {
        return;
    }

    // Find and update existing column config
    for (auto& column : columns) {
        if (column.column_index == config.column_index) {
            column = config;
            return;
        }
    }

    // Add new column config if not found
    columns.push_back(config);
}

int WindowSettings::getSortOrder(int column_index) const {
    for (const auto& column : columns) {
        if (column.column_index == column_index) {
            return column.sort_order;
        }
    }

    return -1; // No sort
}

void WindowSettings::setSortOrder(int column_index, int sort_order) {
    // Validate sort_order: -1 = no sort, 0 = asc, 1 = desc
    if (sort_order < -1 || sort_order > 1) {
        return;
    }

    for (auto& column : columns) {
        if (column.column_index == column_index) {
            column.sort_order = sort_order;
            return;
        }
    }
}

bool WindowSettings::isColumnConfigValid(const ColumnConfig& config) {
    return config.width > 0
           && (config.sort_order == -1 || config.sort_order == 0 || config.sort_order == 1);
}

// Stream operators for serialization
QDataStream& operator<<(QDataStream& stream, const WindowSettings& settings) {
    stream << settings.window_geometry;
    stream << settings.window_state;
    stream << static_cast<int>(settings.columns.size());

    for (const auto& column : settings.columns) {
        stream << column.column_index;
        stream << column.width;
        stream << column.visible;
        stream << column.sort_order;
    }

    stream << settings.splitter_state;

    return stream;
}

QDataStream& operator>>(QDataStream& stream, WindowSettings& settings) {
    stream >> settings.window_geometry;
    stream >> settings.window_state;

    int column_count;
    stream >> column_count;

    settings.columns.clear();
    settings.columns.reserve(column_count);

    for (int i = 0; i < column_count; ++i) {
        WindowSettings::ColumnConfig config;
        stream >> config.column_index;
        stream >> config.width;
        stream >> config.visible;
        stream >> config.sort_order;

        if (WindowSettings::isColumnConfigValid(config)) {
            settings.columns.push_back(config);
        }
    }

    stream >> settings.splitter_state;

    return stream;
}

QDataStream& operator<<(QDataStream& stream, const WindowSettings::ColumnConfig& config) {
    stream << config.column_index;
    stream << config.width;
    stream << config.visible;
    stream << config.sort_order;
    return stream;
}

QDataStream& operator>>(QDataStream& stream, WindowSettings::ColumnConfig& config) {
    stream >> config.column_index;
    stream >> config.width;
    stream >> config.visible;
    stream >> config.sort_order;
    return stream;
}
