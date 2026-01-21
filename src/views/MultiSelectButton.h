#ifndef MULTISELECTBUTTON_H
#define MULTISELECTBUTTON_H

#include <QWidget>
#include <QPushButton>
#include <QMenu>
#include <QStringList>
#include <QAction>

/**
 * @brief Multi-select button with dropdown menu
 *
 * @details A QPushButton that shows a QMenu with checkable actions.
 * Supports selecting one or multiple options, with "All" option
 * to clear all selections.
 *
 * Features:
 * - Multi-select with checkboxes
 * - "All" option to deselect all items
 * - Smart button text display (shows selected items)
 * - Auto-apply filter when selection changes
 *
 * @author SimpleLogView Team
 * @date 2026-01-21
 */
class MultiSelectButton : public QWidget {
    Q_OBJECT

public:
    // Constructor
    explicit MultiSelectButton(const QString& label, const QString& tooltip, QWidget* parent = nullptr);

    // Destructor
    ~MultiSelectButton() override;

    // Set minimum width for the button
    void setMinimumWidth(int width);

    // Enable/disable the button
    void setEnabled(bool enabled);

    // Update the options in the menu
    void updateOptions(const QStringList& options);

    // Get currently selected options
    QStringList getSelectedOptions() const;

    // Reset to "All" (no selection)
    void resetSelection();

signals:
    /**
     * @brief Emitted when selection changes
     *
     * @param selected_options List of selected options (empty if "All" selected)
     */
    void selectionChanged(const QStringList& selected_options);

private:
    // UI components
    QPushButton* button_;
    QMenu* menu_;
    QString label_;  // Label for the button text

    // Helper methods
    void setupUI(const QString& tooltip);
    void setupConnections();
    void updateButtonText();
};

#endif // MULTISELECTBUTTON_H
