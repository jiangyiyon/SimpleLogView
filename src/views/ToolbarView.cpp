#include "ToolbarView.h"
#include <QFileDialog>
#include <QCheckBox>

ToolbarView::ToolbarView(QWidget* parent)
    : QWidget(parent)
    , open_button_(nullptr)
    , level_label_(nullptr)
    , level_combo_(nullptr)
    , tag_label_(nullptr)
    , tag_combo_(nullptr)
    , reset_button_(nullptr)
    , settings_button_(nullptr)
{
    setupUI();
    setupConnections();
}

ToolbarView::~ToolbarView() {
    // Child widgets will be automatically deleted by parent
}

void ToolbarView::setEnabled(bool enabled) {
    open_button_->setEnabled(enabled);
    level_combo_->setEnabled(enabled);
    tag_combo_->setEnabled(enabled);
    reset_button_->setEnabled(enabled);
    settings_button_->setEnabled(enabled);
}

void ToolbarView::updateLevelOptions(const QStringList& levels) {
    if (!level_combo_) {
        return;
    }

    level_combo_->blockSignals(true);
    level_combo_->clear();

    // Add "All" option (no filter)
    level_combo_->addItem("All", QVariant(QStringList())); // Empty list = no filter

    // Add level options with checkboxes
    for (const QString& level : levels) {
        // For MVP, use simple combo (checkboxes in later increment)
        level_combo_->addItem(level);
    }

    level_combo_->blockSignals(false);

    // Select "All" by default
    level_combo_->setCurrentIndex(0);
}

void ToolbarView::updateTagOptions(const QStringList& tags) {
    if (!tag_combo_) {
        return;
    }

    tag_combo_->blockSignals(true);
    tag_combo_->clear();

    // Add "All" option (no filter)
    tag_combo_->addItem("All", QVariant(QStringList())); // Empty list = no filter

    // Add tag options
    for (const QString& tag : tags) {
        tag_combo_->addItem(tag);
    }

    tag_combo_->blockSignals(false);

    // Select "All" by default
    tag_combo_->setCurrentIndex(0);
}

QStringList ToolbarView::getSelectedLevels() const {
    QStringList levels;
    int current_index = level_combo_->currentIndex();

    if (current_index <= 0) {
        // "All" or no selection
        return levels;
    }

    // For MVP, return single selection
    QString level = level_combo_->currentText();
    if (!level.isEmpty() && level != "All") {
        levels.append(level);
    }

    return levels;
}

QStringList ToolbarView::getSelectedTags() const {
    QStringList tags;
    int current_index = tag_combo_->currentIndex();

    if (current_index <= 0) {
        // "All" or no selection
        return tags;
    }

    QString tag = tag_combo_->currentText();
    if (!tag.isEmpty() && tag != "All") {
        tags.append(tag);
    }

    return tags;
}

void ToolbarView::setupUI() {
    // Main layout
    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->setContentsMargins(5, 5, 5, 5);
    layout->setSpacing(10);

    // Open file button
    open_button_ = new QPushButton("Open Log File", this);
    open_button_->setObjectName("openButton");
    open_button_->setToolTip("Open a log file to view");

    // Level filter
    level_label_ = new QLabel("Level:", this);
    level_combo_ = new QComboBox(this);
    level_combo_->setObjectName("levelCombo");
    level_combo_->setToolTip("Filter by log level");
    level_combo_->setMinimumWidth(100);

    // Tag filter
    tag_label_ = new QLabel("Tag:", this);
    tag_combo_ = new QComboBox(this);
    tag_combo_->setObjectName("tagCombo");
    tag_combo_->setToolTip("Filter by tag");
    tag_combo_->setMinimumWidth(100);

    // Reset filter button
    reset_button_ = new QPushButton("Reset", this);
    reset_button_->setObjectName("resetButton");
    reset_button_->setToolTip("Reset all filters");

    // Settings button
    settings_button_ = new QPushButton("Display Settings", this);
    settings_button_->setObjectName("settingsButton");
    settings_button_->setToolTip("Customize display settings");

    // Add widgets to layout
    layout->addWidget(open_button_);
    layout->addWidget(level_label_);
    layout->addWidget(level_combo_);
    layout->addWidget(tag_label_);
    layout->addWidget(tag_combo_);
    layout->addWidget(reset_button_);
    layout->addWidget(settings_button_);
    layout->addStretch();

    setLayout(layout);
}

void ToolbarView::setupConnections() {
    // Connect open button
    connect(open_button_, &QPushButton::clicked,
            this, [this]() {
                emit openFileRequested();
            });

    // Connect level combo
    connect(level_combo_, QOverload<const QString&>::of(&QComboBox::currentTextChanged),
            this, [this]() {
                applyCurrentFilter();
            });

    // Connect tag combo
    connect(tag_combo_, QOverload<const QString&>::of(&QComboBox::currentTextChanged),
            this, [this]() {
                applyCurrentFilter();
            });

    // Connect reset button
    connect(reset_button_, &QPushButton::clicked,
            this, [this]() {
                emit resetFilterRequested();
                level_combo_->setCurrentIndex(0);
                tag_combo_->setCurrentIndex(0);
            });

    // Connect settings button
    connect(settings_button_, &QPushButton::clicked,
            this, [this]() {
                // For MVP, we'll use default color scheme
                ColorScheme default_scheme;
                emit displaySettingsRequested(default_scheme);
            });
}

void ToolbarView::applyCurrentFilter() {
    LogFilterCriteria filter;

    // Level filter
    QStringList levels = getSelectedLevels();
    filter.selected_levels.clear();
    for (const QString& level : levels) {
        filter.selected_levels.push_back(level.toStdString());
    }
    filter.level_filter_enabled = !levels.isEmpty();

    // Tag filter
    QStringList tags = getSelectedTags();
    filter.selected_tags.clear();
    for (const QString& tag : tags) {
        filter.selected_tags.push_back(tag.toStdString());
    }
    filter.tag_filter_enabled = !tags.isEmpty();

    // No regex filter in MVP (User Story 2)
    filter.regex_filter_enabled = false;

    emit filterRequested(filter);
}
