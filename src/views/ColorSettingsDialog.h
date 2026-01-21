#ifndef COLORSETTINGSDIALOG_H
#define COLORSETTINGSDIALOG_H

#include <QDialog>
#include <QPushButton>
#include <QLabel>
#include <QColorDialog>
#include "../models/ColorScheme.h"

/**
 * @brief Dialog for customizing display colors
 *
 * @details Allows users to customize color scheme for log display,
 * including log levels, regex highlighting, and UI colors.
 *
 * @author SimpleLogView Team
 * @date 2026-01-21
 */
class ColorSettingsDialog : public QDialog {
    Q_OBJECT

public:
    explicit ColorSettingsDialog(const ColorScheme& current_scheme, QWidget* parent = nullptr);
    ~ColorSettingsDialog() override = default;

    // Get the configured color scheme
    ColorScheme getColorScheme() const;

private slots:
    void onInfoColorButtonClicked();
    void onDebugColorButtonClicked();
    void onWarningColorButtonClicked();
    void onErrorColorButtonClicked();
    void onCustomLevelColorButtonClicked();
    void onRegexMatchColorButtonClicked();
    void onBackgroundColorButtonClicked();
    void onTextColorButtonClicked();
    void onSelectionColorButtonClicked();
    void onResetToDefaultsClicked();
    void onOkClicked();
    void onCancelClicked();

private:
    void setupUI();
    void updateColorButtons();
    void showColorDialog(QColor& color, const QString& title);

    // Color scheme being edited
    ColorScheme scheme_;

    // Color buttons
    QPushButton* info_color_button_;
    QPushButton* debug_color_button_;
    QPushButton* warning_color_button_;
    QPushButton* error_color_button_;
    QPushButton* custom_level_color_button_;
    QPushButton* regex_match_color_button_;
    QPushButton* background_color_button_;
    QPushButton* text_color_button_;
    QPushButton* selection_color_button_;

    // Action buttons
    QPushButton* ok_button_;
    QPushButton* cancel_button_;
    QPushButton* reset_button_;
};

#endif // COLORSETTINGSDIALOG_H
