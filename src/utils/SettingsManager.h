#ifndef SETTINGSMANAGER_H
#define SETTINGSMANAGER_H

#include <QSettings>
#include <QString>
#include <QWidget>
#include <QMainWindow>

// Forward declarations
class ColorScheme;
class WindowSettings;

/**
 * @brief Settings persistence manager using QSettings
 *
 * @details Provides cross-platform settings persistence using QSettings
 * with IniFormat for portability.
 *
 * Supports window settings, color schemes, and application preferences.
 *
 * @pattern None (Utility class)
 *
 * @note Settings are organized in groups for hierarchical organization.
 *       Filter criteria are NOT persisted per spec requirement FR-024.
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
class SettingsManager {
public:
    // Constructor
    explicit SettingsManager(QObject* parent = nullptr);

    // Destructor
    ~SettingsManager() = default;

    // Singleton access
    static SettingsManager& instance();

    // Window settings
    void saveWindowGeometry(QWidget* widget, const QString& name = "MainWindow");
    void restoreWindowGeometry(QWidget* widget, const QString& name = "MainWindow");
    void saveWindowState(QMainWindow* widget, const QString& name = "MainWindow");
    void restoreWindowState(QMainWindow* widget, const QString& name = "MainWindow");

    // Color scheme settings
    void saveColorScheme(const ColorScheme& scheme);
    ColorScheme loadColorScheme();

    // Window settings (full memento)
    void saveWindowSettings(const WindowSettings& settings);
    WindowSettings loadWindowSettings();

    // General application settings
    void saveLastOpenedFile(const QString& file_path);
    QString loadLastOpenedFile();

    void saveMaxFileSizeMB(int size_mb);
    int loadMaxFileSizeMB();

    void saveAutoLoadLastFile(bool enabled);
    bool loadAutoLoadLastFile();

    // Reset settings to defaults
    void resetToDefaults();

    // Clear all settings
    void clearAll();

    // Get underlying QSettings object
    QSettings* settings();

private:
    QSettings settings_;

    // Singleton instance
    static SettingsManager* instance_;
};

#endif // SETTINGSMANAGER_H
