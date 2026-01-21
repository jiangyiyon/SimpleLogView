#include "ColorSettingsDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QFormLayout>
#include <QColorDialog>

ColorSettingsDialog::ColorSettingsDialog(const ColorScheme& current_scheme, QWidget* parent)
    : QDialog(parent)
    , scheme_(current_scheme)
    , info_color_button_(nullptr)
    , debug_color_button_(nullptr)
    , warning_color_button_(nullptr)
    , error_color_button_(nullptr)
    , custom_level_color_button_(nullptr)
    , regex_match_color_button_(nullptr)
    , background_color_button_(nullptr)
    , text_color_button_(nullptr)
    , selection_color_button_(nullptr)
    , ok_button_(nullptr)
    , cancel_button_(nullptr)
    , reset_button_(nullptr)
{
    setupUI();
    updateColorButtons();
}

void ColorSettingsDialog::setupUI() {
    setWindowTitle("Display Settings");
    setMinimumSize(400, 500);

    QVBoxLayout* main_layout = new QVBoxLayout(this);

    // Log Level Colors
    QGroupBox* level_group = new QGroupBox("Log Level Colors", this);
    QFormLayout* level_layout = new QFormLayout(level_group);

    info_color_button_ = new QPushButton(this);
    info_color_button_->setMinimumWidth(100);
    connect(info_color_button_, &QPushButton::clicked, this, &ColorSettingsDialog::onInfoColorButtonClicked);
    level_layout->addRow("Info:", info_color_button_);

    debug_color_button_ = new QPushButton(this);
    debug_color_button_->setMinimumWidth(100);
    connect(debug_color_button_, &QPushButton::clicked, this, &ColorSettingsDialog::onDebugColorButtonClicked);
    level_layout->addRow("Debug:", debug_color_button_);

    warning_color_button_ = new QPushButton(this);
    warning_color_button_->setMinimumWidth(100);
    connect(warning_color_button_, &QPushButton::clicked, this, &ColorSettingsDialog::onWarningColorButtonClicked);
    level_layout->addRow("Warning:", warning_color_button_);

    error_color_button_ = new QPushButton(this);
    error_color_button_->setMinimumWidth(100);
    connect(error_color_button_, &QPushButton::clicked, this, &ColorSettingsDialog::onErrorColorButtonClicked);
    level_layout->addRow("Error:", error_color_button_);

    custom_level_color_button_ = new QPushButton(this);
    custom_level_color_button_->setMinimumWidth(100);
    connect(custom_level_color_button_, &QPushButton::clicked, this, &ColorSettingsDialog::onCustomLevelColorButtonClicked);
    level_layout->addRow("Custom Level:", custom_level_color_button_);

    main_layout->addWidget(level_group);

    // Highlighting Colors
    QGroupBox* highlight_group = new QGroupBox("Highlighting Colors", this);
    QFormLayout* highlight_layout = new QFormLayout(highlight_group);

    regex_match_color_button_ = new QPushButton(this);
    regex_match_color_button_->setMinimumWidth(100);
    connect(regex_match_color_button_, &QPushButton::clicked, this, &ColorSettingsDialog::onRegexMatchColorButtonClicked);
    highlight_layout->addRow("Regex Match:", regex_match_color_button_);

    main_layout->addWidget(highlight_group);

    // UI Colors
    QGroupBox* ui_group = new QGroupBox("UI Colors", this);
    QFormLayout* ui_layout = new QFormLayout(ui_group);

    background_color_button_ = new QPushButton(this);
    background_color_button_->setMinimumWidth(100);
    connect(background_color_button_, &QPushButton::clicked, this, &ColorSettingsDialog::onBackgroundColorButtonClicked);
    ui_layout->addRow("Background:", background_color_button_);

    text_color_button_ = new QPushButton(this);
    text_color_button_->setMinimumWidth(100);
    connect(text_color_button_, &QPushButton::clicked, this, &ColorSettingsDialog::onTextColorButtonClicked);
    ui_layout->addRow("Text:", text_color_button_);

    selection_color_button_ = new QPushButton(this);
    selection_color_button_->setMinimumWidth(100);
    connect(selection_color_button_, &QPushButton::clicked, this, &ColorSettingsDialog::onSelectionColorButtonClicked);
    ui_layout->addRow("Selection:", selection_color_button_);

    main_layout->addWidget(ui_group);

    // Action buttons
    QHBoxLayout* button_layout = new QHBoxLayout();
    button_layout->addStretch();

    reset_button_ = new QPushButton("Reset to Defaults", this);
    connect(reset_button_, &QPushButton::clicked, this, &ColorSettingsDialog::onResetToDefaultsClicked);
    button_layout->addWidget(reset_button_);

    cancel_button_ = new QPushButton("Cancel", this);
    connect(cancel_button_, &QPushButton::clicked, this, &ColorSettingsDialog::onCancelClicked);
    button_layout->addWidget(cancel_button_);

    ok_button_ = new QPushButton("OK", this);
    ok_button_->setDefault(true);
    connect(ok_button_, &QPushButton::clicked, this, &ColorSettingsDialog::onOkClicked);
    button_layout->addWidget(ok_button_);

    main_layout->addLayout(button_layout);
    setLayout(main_layout);
}

void ColorSettingsDialog::updateColorButtons() {
    auto updateButton = [](QPushButton* button, const QColor& color) {
        button->setStyleSheet(QString(
            "QPushButton {"
            "  background-color: %1;"
            "  color: %2;"
            "  border: 1px solid #ccc;"
            "  border-radius: 3px;"
            "  padding: 5px;"
            "}"
        ).arg(color.name()).arg(color.lightness() > 128 ? "black" : "white"));
        button->setText(color.name());
    };

    updateButton(info_color_button_, scheme_.info_color);
    updateButton(debug_color_button_, scheme_.debug_color);
    updateButton(warning_color_button_, scheme_.warning_color);
    updateButton(error_color_button_, scheme_.error_color);
    updateButton(custom_level_color_button_, scheme_.custom_level_color);
    updateButton(regex_match_color_button_, scheme_.regex_match_color);
    updateButton(background_color_button_, scheme_.background_color);
    updateButton(text_color_button_, scheme_.text_color);
    updateButton(selection_color_button_, scheme_.selection_color);
}

void ColorSettingsDialog::showColorDialog(QColor& color, const QString& title) {
    QColorDialog dialog(color, this);
    dialog.setWindowTitle(title);
    dialog.setOption(QColorDialog::ShowAlphaChannel, false);

    if (dialog.exec() == QDialog::Accepted) {
        color = dialog.selectedColor();
    }
}

ColorScheme ColorSettingsDialog::getColorScheme() const {
    return scheme_;
}

void ColorSettingsDialog::onInfoColorButtonClicked() {
    showColorDialog(scheme_.info_color, "Select Info Color");
    updateColorButtons();
}

void ColorSettingsDialog::onDebugColorButtonClicked() {
    showColorDialog(scheme_.debug_color, "Select Debug Color");
    updateColorButtons();
}

void ColorSettingsDialog::onWarningColorButtonClicked() {
    showColorDialog(scheme_.warning_color, "Select Warning Color");
    updateColorButtons();
}

void ColorSettingsDialog::onErrorColorButtonClicked() {
    showColorDialog(scheme_.error_color, "Select Error Color");
    updateColorButtons();
}

void ColorSettingsDialog::onCustomLevelColorButtonClicked() {
    showColorDialog(scheme_.custom_level_color, "Select Custom Level Color");
    updateColorButtons();
}

void ColorSettingsDialog::onRegexMatchColorButtonClicked() {
    showColorDialog(scheme_.regex_match_color, "Select Regex Match Color");
    updateColorButtons();
}

void ColorSettingsDialog::onBackgroundColorButtonClicked() {
    showColorDialog(scheme_.background_color, "Select Background Color");
    updateColorButtons();
}

void ColorSettingsDialog::onTextColorButtonClicked() {
    showColorDialog(scheme_.text_color, "Select Text Color");
    updateColorButtons();
}

void ColorSettingsDialog::onSelectionColorButtonClicked() {
    showColorDialog(scheme_.selection_color, "Select Selection Color");
    updateColorButtons();
}

void ColorSettingsDialog::onResetToDefaultsClicked() {
    scheme_.resetToDefaults();
    updateColorButtons();
}

void ColorSettingsDialog::onOkClicked() {
    accept();
}

void ColorSettingsDialog::onCancelClicked() {
    reject();
}
