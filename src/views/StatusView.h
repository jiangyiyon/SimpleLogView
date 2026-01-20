#ifndef STATUSVIEW_H
#define STATUSVIEW_H

#include <QWidget>
#include <QLabel>
#include <QProgressBar>
#include <QHBoxLayout>

/**
 * @brief Status bar with message display and progress
 *
 * @details Shows status messages and loading progress
 * with a progress bar widget.
 *
 * Components:
 * - Status message label
 * - Progress bar (0-100%)
 *
 * @pattern Composite (Design Pattern)
 * @role Leaf component (Composite pattern participant)
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
class StatusView : public QWidget {
    Q_OBJECT

public:
    // Constructor
    explicit StatusView(QWidget* parent = nullptr);

    // Destructor
    ~StatusView() override;

    // Set status message
    void setMessage(const QString& message);

    // Show/hide progress bar
    void showProgress();
    void hideProgress();

    // Update progress
    void setProgress(int current, int total);

    // Show progress with values
    void showProgress(int current, int total);

    // Clear status
    void clear();

signals:
    /**
     * @brief Status message changed signal
     *
     * For testing/monitoring purposes
     */
    void statusChanged(const QString& message);

private:
    // UI components
    QLabel* status_label_;
    QProgressBar* progress_bar_;

    // Helper methods
    void setupUI();
};

#endif // STATUSVIEW_H
