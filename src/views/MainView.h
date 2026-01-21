#ifndef MAINVIEW_H
#define MAINVIEW_H

#include <QMainWindow>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPointer>
#include <QProgressDialog>
#include "models/LogFilterCriteria.h"

// Forward declarations
class ToolbarView;
class LogTableView;
class StatusView;
class LogModel;
class MainPresenter;

/**
 * @brief Main view window (Composite pattern root)
 *
 * @details Root of UI component tree using Composite pattern.
 * Contains ToolbarView, LogTableView, and StatusView as child components.
 *
 * Responsibilities:
 * - Window management (geometry, closing)
 * - Coordinate child view components
 * - Display loading progress dialog
 *
 * @pattern Composite (Design Pattern)
 * @role Composite (Composite pattern participant - root component)
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
class MainView : public QMainWindow  {
    Q_OBJECT

public:
    // Constructor
    explicit MainView(QWidget* parent = nullptr);

    // Destructor
    ~MainView() override;

    // Set presenter (Mediator pattern: Presenter mediates Model-View)
    void setPresenter(MainPresenter* presenter);

    // Get child components (for testing/integration)
    ToolbarView* toolbar() const;
    LogTableView* logTable() const;
    StatusView* status() const;

    // High-level interface for UI updates (encapsulation)
    void updateFilterOptions(const QStringList& levels, const QStringList& tags);
    void setLogModel(class LogModel* model);

    // Window settings (for persistence)
    QByteArray getWindowGeometry() const;
    QByteArray getWindowState() const;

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
     */
    void filterRequested(const LogFilterCriteria& filter);

    /**
     * @brief Filter reset requested signal
     */
    void resetFilterRequested();

    /**
     * @brief Window closing signal
     *
     * Emitted when window is about to close
     */
    void windowClosing();

private slots:
    /**
     * @brief Display settings requested slot
     *
     * Opens color settings dialog and applies selected scheme
     */
    void onDisplaySettingsRequested();

private slots:
    /**
     * @brief File loading started slot
     *
     * Presenter notifies View of loading state
     */
    void onFileLoadingStarted();

    /**
     * @brief File loading progress slot
     *
     * @param lines_loaded Number of lines loaded so far
     * @param total_lines Estimated total lines
     */
    void onFileLoadingProgress(int lines_loaded, int total_lines);

    /**
     * @brief File loading completed slot
     *
     * @param filePath Path to loaded file
     * @param entry_count Number of entries loaded
     */
    void onFileLoadingCompleted(const QString& filePath, int entry_count);

    /**
     * @brief File loading error slot
     *
     * @param filePath Path that failed to load
     * @param error_message Error description
     */
    void onFileLoadingError(const QString& filePath, const QString& error_message);

    /**
     * @brief Filter applied slot
     *
     * @param match_count Number of entries matching filter
     */
    void onFilterApplied(int match_count);

    /**
     * @brief Status update slot
     *
     * @param message Status message to display
     */
    void onStatusUpdate(const QString& message);

    /**
     * @brief Data buffering state changed slot
     *
     * @param buffering True if buffering is in progress
     */
    void onBufferingStateChanged(bool buffering);

protected:
        // Event handlers
        void closeEvent(QCloseEvent* event) override;

        /**
         * @brief Resize event handler
         *
         * @param event Resize event
         * @note DOES NOT call resizeColumnsToContents for performance reasons.
         *       Columns are adjusted automatically via stretchLastSection.
         *       resizeColumnsToContents is only called once after data load.
         */
        void resizeEvent(QResizeEvent* event) override;
private:
    // Child components (Composite pattern)
    QPointer<ToolbarView> toolbar_view_;
    QPointer<LogTableView> log_table_view_;
    QPointer<StatusView> status_view_;

    // Presenter (Mediator pattern)
    QPointer<MainPresenter> presenter_;

    // Layouts
    QVBoxLayout* main_layout_;
    QHBoxLayout* top_layout_;
    QVBoxLayout* center_layout_;
    QHBoxLayout* bottom_layout_;

    // Window state
    bool is_loading_;
    QString current_file_path_;

    // Loading progress dialog (Qt object, use QPointer)
    QPointer<QProgressDialog> loading_dialog_;

    // Helper methods
    void setupUI();
    void setupLayouts();
    void connectPresenterSignals();
    void showLoadingProgress(const QString& message, int current, int total);
    void hideLoadingProgress();
};

#endif // MAINVIEW_H
