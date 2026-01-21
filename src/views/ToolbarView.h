#ifndef TOOLBARVIEW_H
#define TOOLBARVIEW_H

#include <QWidget>
#include <QHBoxLayout>
#include <QPushButton>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>

#include "models/ColorScheme.h"
#include "models/LogFilterCriteria.h"
#include "MultiSelectButton.h"

/**
 * @brief Toolbar with file and filter controls
 *
 * @details Provides file open button and filter controls
 * for level, tag, and regex filtering.
 *
 * Components:
 * - Open file button
 * - Level filter dropdown (multi-select)
 * - Tag filter dropdown (multi-select)
 * - Regex filter input field
 * - Reset filter button
 *
 * @pattern Composite (Design Pattern)
 * @role Leaf component (Composite pattern participant)
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
class ToolbarView : public QWidget {
    Q_OBJECT

public:
    // Constructor
    explicit ToolbarView(QWidget* parent = nullptr);

    // Destructor
    ~ToolbarView() override;

    // Enable/disable controls (during file loading)
    void setEnabled(bool enabled);

    // Update filter options from Model data
    void updateLevelOptions(const QStringList& levels);
    void updateTagOptions(const QStringList& tags);

    // Get current filter selections
    QStringList getSelectedLevels() const;
    QStringList getSelectedTags() const;
    QString getRegexPattern() const;

signals:
    /**
     * @brief File open requested signal
     *
     * Mediator pattern: View signals user actions to Presenter
     */
    void openFileRequested();

    /**
     * @brief Filter requested signal
     *
     * @param filter Filter criteria to apply
     * Mediator pattern: View signals filter request to Presenter
     */
    void filterRequested(const LogFilterCriteria& filter);

    /**
     * @brief Filter reset requested signal
     *
     * Mediator pattern: View signals reset to Presenter
     */
    void resetFilterRequested();

    /**
     * @brief Display settings requested signal
     *
     * Mediator pattern: View signals settings request to Presenter
     */
    void displaySettingsRequested();

private:
    // UI components
    QPushButton* open_button_;
    QLabel* level_label_;
    MultiSelectButton* level_button_;  // Multi-select button for levels
    QLabel* tag_label_;
    MultiSelectButton* tag_button_;   // Multi-select button for tags
    QLabel* regex_label_;
    QLineEdit* regex_edit_;           // Regex input field
    QPushButton* apply_button_;        // Apply button for regex
    QPushButton* reset_button_;
    QPushButton* settings_button_;

    // Helper methods
    void setupUI();
    void setupConnections();
    void applyCurrentFilter();
};

#endif // TOOLBARVIEW_H
