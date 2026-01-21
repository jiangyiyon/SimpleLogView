#include "ToolbarView.h"
#include "ColorSettingsDialog.h"
#include <QFileDialog>

ToolbarView::ToolbarView(QWidget* parent)
    : QWidget(parent)
    , open_button_(nullptr)
    , level_label_(nullptr)
    , level_button_(nullptr)
    , tag_label_(nullptr)
    , tag_button_(nullptr)
    , regex_label_(nullptr)
    , regex_edit_(nullptr)
    , apply_button_(nullptr)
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
    level_button_->setEnabled(enabled);
    tag_button_->setEnabled(enabled);
    regex_edit_->setEnabled(enabled);
    apply_button_->setEnabled(enabled);
    reset_button_->setEnabled(enabled);
    settings_button_->setEnabled(enabled);
}

void ToolbarView::updateLevelOptions(const QStringList& levels) {
    if (!level_button_) {
        return;
    }

    level_button_->updateOptions(levels);
}

void ToolbarView::updateTagOptions(const QStringList& tags) {
    if (!tag_button_) {
        return;
    }

    tag_button_->updateOptions(tags);
}

QStringList ToolbarView::getSelectedLevels() const {
    if (!level_button_) {
        return QStringList();
    }

    return level_button_->getSelectedOptions();
}

QStringList ToolbarView::getSelectedTags() const {
    if (!tag_button_) {
        return QStringList();
    }

    return tag_button_->getSelectedOptions();
}

QString ToolbarView::getRegexPattern() const {
    if (!regex_edit_) {
        return QString();
    }

    return regex_edit_->text().trimmed();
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
    level_button_ = new MultiSelectButton("All", "Filter by log level (multi-select)", this);
    level_button_->setMinimumWidth(120);

    // Tag filter
    tag_label_ = new QLabel("Tag:", this);
    tag_button_ = new MultiSelectButton("All", "Filter by tag (multi-select)", this);
    tag_button_->setMinimumWidth(120);

    // Regex filter
    regex_label_ = new QLabel("Regex:", this);

    regex_edit_ = new QLineEdit(this);
    regex_edit_->setObjectName("regexEdit");
    regex_edit_->setPlaceholderText("Enter regex pattern...");
    regex_edit_->setToolTip("Enter regular expression to filter log content");
    regex_edit_->setMinimumWidth(150);
    regex_edit_->setStyleSheet(
        "QLineEdit {"
        "  border: 1px solid #ccc;"
        "  border-radius: 3px;"
        "  padding: 2px 5px;"
        "  background-color: #fff;"
        "}"
        "QLineEdit:focus {"
        "  border: 1px solid #4a90e2;"
        "}"
    );

    apply_button_ = new QPushButton("Apply", this);
    apply_button_->setObjectName("applyButton");
    apply_button_->setToolTip("Apply regex filter");
    apply_button_->setMinimumWidth(60);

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
    layout->addWidget(level_button_);
    layout->addWidget(tag_label_);
    layout->addWidget(tag_button_);
    layout->addWidget(regex_label_);
    layout->addWidget(regex_edit_);
    layout->addWidget(apply_button_);
    layout->addWidget(reset_button_);
    layout->addWidget(settings_button_);
    layout->addStretch();

    setLayout(layout);
}

void ToolbarView::setupConnections() {
    // Connect open button
    connect(open_button_, &QPushButton::clicked,
            this, [this]() {
                qDebug() << "Open button clicked";
                emit openFileRequested();
            });

    // Connect level button selection changes
    connect(level_button_, &MultiSelectButton::selectionChanged,
            this, [this](const QStringList& selected_levels) {
                Q_UNUSED(selected_levels);
                applyCurrentFilter();
            });

    // Connect tag button selection changes
    connect(tag_button_, &MultiSelectButton::selectionChanged,
            this, [this](const QStringList& selected_tags) {
                Q_UNUSED(selected_tags);
                applyCurrentFilter();
            });

    // Connect apply button
    connect(apply_button_, &QPushButton::clicked,
            this, [this]() {
                qDebug() << "Apply button clicked";
                applyCurrentFilter();
            });

    // Connect reset button
    connect(reset_button_, &QPushButton::clicked,
            this, [this]() {
                qDebug() << "Reset button clicked";

                // Reset level selections
                if (level_button_) {
                    level_button_->resetSelection();
                }

                // Reset tag selections
                if (tag_button_) {
                    tag_button_->resetSelection();
                }

                // Clear regex input
                if (regex_edit_) {
                    regex_edit_->clear();
                }

                // Emit reset request after state is updated
                emit resetFilterRequested();
            });

    // Connect settings button
    connect(settings_button_, &QPushButton::clicked,
            this, [this]() {
                emit displaySettingsRequested();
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

    // Regex filter
    QString regex_pattern = getRegexPattern();
    filter.regex_pattern = regex_pattern;
    filter.regex_filter_enabled = !regex_pattern.isEmpty();
    filter.regex_case_sensitive = false; // Case-insensitive by default

    emit filterRequested(filter);
}
