#include "SettingsManager.h"
#include "ColorScheme.h"
#include "WindowSettings.h"

SettingsManager* SettingsManager::instance_ = nullptr;

SettingsManager::SettingsManager(QObject* parent)
    : settings_("SimpleLogView", "SimpleLogView")
{
    settings_.setParent(parent);
}

SettingsManager& SettingsManager::instance() {
    if (!instance_) {
        static SettingsManager instance;
        instance_ = &instance;
    }
    return *instance_;
}

void SettingsManager::saveWindowGeometry(QWidget* widget, const QString& name) {
    settings_.beginGroup("Windows");
    settings_.beginGroup(name);

    settings_.setValue("geometry", widget->saveGeometry());

    settings_.endGroup();
    settings_.endGroup();

    settings_.sync();
}

void SettingsManager::restoreWindowGeometry(QWidget* widget, const QString& name) {
    settings_.beginGroup("Windows");
    settings_.beginGroup(name);

    QVariant geometry = settings_.value("geometry");
    if (!geometry.isNull()) {
        widget->restoreGeometry(geometry.toByteArray());
    }

    settings_.endGroup();
    settings_.endGroup();
}

void SettingsManager::saveWindowState(QMainWindow* widget, const QString& name) {
    settings_.beginGroup("Windows");
    settings_.beginGroup(name);

    settings_.setValue("state", widget->saveState());

    settings_.endGroup();
    settings_.endGroup();

    settings_.sync();
}

void SettingsManager::restoreWindowState(QMainWindow* widget, const QString& name) {
    settings_.beginGroup("Windows");
    settings_.beginGroup(name);

    QVariant state = settings_.value("state");
    if (!state.isNull()) {
        widget->restoreState(state.toByteArray());
    }

    settings_.endGroup();
    settings_.endGroup();
}

void SettingsManager::saveColorScheme(const ColorScheme& scheme) {
    settings_.beginGroup("ColorScheme");

    settings_.setValue("scheme_data", scheme.serialize());

    settings_.endGroup();
    settings_.sync();
}

ColorScheme SettingsManager::loadColorScheme() {
    settings_.beginGroup("ColorScheme");

    QVariant data = settings_.value("scheme_data");
    ColorScheme scheme;

    if (!data.isNull()) {
        scheme = ColorScheme::deserialize(data.toByteArray());
    } else {
        // Return default scheme if none saved
        scheme.resetToDefaults();
    }

    settings_.endGroup();

    return scheme;
}

void SettingsManager::saveWindowSettings(const WindowSettings& settings) {
    settings_.beginGroup("WindowSettings");

    settings_.setValue("settings_data", settings.serialize());

    settings_.endGroup();
    settings_.sync();
}

WindowSettings SettingsManager::loadWindowSettings() {
    settings_.beginGroup("WindowSettings");

    QVariant data = settings_.value("settings_data");
    WindowSettings settings_obj;

    if (!data.isNull()) {
        settings_obj = WindowSettings::deserialize(data.toByteArray());
    } else {
        // Return default settings if none saved
        settings_obj.initializeDefaults();
    }

    settings_.endGroup();

    return settings_obj;
}

void SettingsManager::saveLastOpenedFile(const QString& file_path) {
    settings_.setValue("General/LastOpenedFile", file_path);
    settings_.sync();
}

QString SettingsManager::loadLastOpenedFile() {
    return settings_.value("General/LastOpenedFile", QString()).toString();
}

void SettingsManager::saveMaxFileSizeMB(int size_mb) {
    settings_.setValue("General/MaxFileSizeMB", size_mb);
    settings_.sync();
}

int SettingsManager::loadMaxFileSizeMB() {
    return settings_.value("General/MaxFileSizeMB", 70).toInt();
}

void SettingsManager::saveAutoLoadLastFile(bool enabled) {
    settings_.setValue("General/AutoLoadLastFile", enabled);
    settings_.sync();
}

bool SettingsManager::loadAutoLoadLastFile() {
    return settings_.value("General/AutoLoadLastFile", false).toBool();
}

void SettingsManager::resetToDefaults() {
    // Clear all settings
    clearAll();

    // Initialize with defaults will happen on next load
    settings_.sync();
}

void SettingsManager::clearAll() {
    settings_.clear();
    settings_.sync();
}

QSettings* SettingsManager::settings() {
    return &settings_;
}
