#include "MultiSelectButton.h"
#include <QHBoxLayout>

MultiSelectButton::MultiSelectButton(const QString& label, const QString& tooltip, QWidget* parent)
    : QWidget(parent)
    , button_(nullptr)
    , menu_(nullptr)
    , label_(label)
{
    setupUI(tooltip);
    setupConnections();
}

MultiSelectButton::~MultiSelectButton() {
    // Child widgets will be automatically deleted by parent
}

/**
 * @brief Set minimum width for the button
 *
 * If the internal button object exists, set its minimum width value.
 *
 * @param width Minimum width value to set (pixels)
 */
void MultiSelectButton::setMinimumWidth(int width) {
    if (button_) {
        button_->setMinimumWidth(width);
    }
}

void MultiSelectButton::setEnabled(bool enabled) {
    if (button_) {
        button_->setEnabled(enabled);
    }
}

void MultiSelectButton::updateOptions(const QStringList& options) {
    if (!menu_) {
        return;
    }

    // Clear existing actions
    menu_->clear();

    // Add "All" option
    QAction* all_action = menu_->addAction("All");
    all_action->setCheckable(true);
    all_action->setChecked(true);  // Default to "All" selected

    // Add options
    for (const QString& option : options) {
        QAction* action = menu_->addAction(option);
        action->setCheckable(true);
        action->setChecked(false);  // Default to unselected
    }

    // Update button text
    updateButtonText();
}

QStringList MultiSelectButton::getSelectedOptions() const {
    QStringList options;

    if (!menu_) {
        return options;
    }

    // Check if "All" is selected
    QList<QAction*> actions = menu_->actions();
    if (!actions.isEmpty()) {
        QAction* all_action = actions.first();
        if (all_action->text() == "All" && all_action->isChecked()) {
            return options;  // "All" selected means no filter
        }
    }

    // Get selected options
    for (QAction* action : actions) {
        if (action->text() != "All" && action->isChecked()) {
            options.append(action->text());
        }
    }

    return options;
}

void MultiSelectButton::resetSelection() {
    if (!menu_) {
        return;
    }

    QList<QAction*> actions = menu_->actions();
    for (QAction* action : actions) {
        action->setChecked(action->text() == "All");
    }

    updateButtonText();
}

void MultiSelectButton::setupUI(const QString& tooltip) {
    // Create horizontal layout
    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // Create button with flat style
    button_ = new QPushButton("All", this);
    button_->setObjectName("multiSelectButton");
    button_->setToolTip(tooltip);
    button_->setMinimumWidth(120);
    button_->setFlat(true);  // Flat style (no 3D effect)

    // Set stylesheet to remove pressed effect
    button_->setStyleSheet(
        "QPushButton {"
        "  border: 1px solid #ccc;"
        "  border-radius: 3px;"
        "  padding: 2px 8px;"
        "  background-color: #f5f5f5;"
        "}"
        "QPushButton:hover {"
        "  background-color: #e0e0e0;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #d0d0d0;"
        "}"
    );

    // Create menu
    menu_ = new QMenu(this);
    button_->setMenu(menu_);

    // Add to layout
    layout->addWidget(button_);

    setLayout(layout);
}

void MultiSelectButton::setupConnections() {
    if (!menu_) {
        return;
    }

    // Connect menu actions
    connect(menu_, &QMenu::triggered, this, [this](QAction* action) {
        Q_UNUSED(action);

        // Handle "All" selection logic
        QList<QAction*> actions = menu_->actions();
        if (!actions.isEmpty()) {
            QAction* all_action = actions.first();
            if (action == all_action) {
                // "All" was clicked - uncheck all other actions
                all_action->setChecked(true);
                for (int i = 1; i < actions.size(); ++i) {
                    actions[i]->setChecked(false);
                }
            } else {
                // A specific option was clicked
                if (action->isChecked()) {
                    // Uncheck "All" if an option is checked
                    all_action->setChecked(false);
                } else {
                    // Check "All" if no options are checked
                    bool any_checked = false;
                    for (int i = 1; i < actions.size(); ++i) {
                        if (actions[i]->isChecked()) {
                            any_checked = true;
                            break;
                        }
                    }
                    if (!any_checked) {
                        all_action->setChecked(true);
                    }
                }
            }
        }

        // Update button text and emit signal
        updateButtonText();
        emit selectionChanged(getSelectedOptions());
    });
}

void MultiSelectButton::updateButtonText() {
    if (!button_ || !menu_) {
        return;
    }

    QStringList selected_options = getSelectedOptions();

    if (selected_options.isEmpty()) {
        button_->setText(label_);
    } else {
        // Show up to 3 options, then add "+N more"
        QString text;
        int count = qMin(selected_options.size(), 3);
        for (int i = 0; i < count; ++i) {
            if (i > 0) text += ", ";
            text += selected_options[i];
        }
        if (selected_options.size() > 3) {
            text += QString(" (+%1 more)").arg(selected_options.size() - 3);
        }
        button_->setText(text);
    }
}
