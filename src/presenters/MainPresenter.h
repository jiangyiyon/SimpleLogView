#ifndef MAINPRESENTER_H
#define MAINPRESENTER_H

#include <QObject>
#include <QPointer>
#include "models/LogModel.h"
#include "models/LogFilterCriteria.h"
#include "models/ColorScheme.h"
#include "utils/SettingsManager.h"

// Forward declarations
class MainView;

/**
 * @brief Main presenter coordinating Model and View
 *
 * @details Implements Mediator pattern to coordinate between
 * LogModel (data layer) and MainView (UI layer).
 *
 * Responsibilities:
 * - Handle file loading and error states
 * - Coordinate filtering operations
 * - Manage color scheme changes
 * - Persist application settings
 *
 * @pattern Mediator (Design Pattern)
 * @role Mediator (Mediator pattern participant)
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
class MainPresenter : public QObject {
    Q_OBJECT

public:
    // Constructor
    explicit MainPresenter(QObject* parent = nullptr);

    // Destructor
    ~MainPresenter() override;

    // Set view (Mediator pattern: Presenter mediates Model-View)
    void setView(MainView* view);

    // Get model
    LogModel* model() const;

    // File operations
    void openFile(const QString& filePath);
    void cancelFileLoading();

    // Filter operations
    void applyFilter(const LogFilterCriteria& filter);
    void resetFilter();
    LogFilterCriteria currentFilter() const;

    // Settings operations
    void saveSettings();
    void loadSettings();
    void resetToDefaults();

    // Get statistics
    int totalEntryCount() const;
    int filteredEntryCount() const;
    QStringList detectedLevels() const;
    QStringList detectedTags() const;

signals:
    /**
     * @brief File loading started signal
     */
    void fileLoadingStarted();

    /**
     * @brief File loading completed signal
     *
     * @param filePath Path to loaded file
     * @param entry_count Number of entries loaded
     */
    void fileLoadingCompleted(const QString& filePath, int entry_count);

    /**
     * @brief File loading error signal
     *
     * @param filePath Path that failed to load
     * @param error_message Error description
     */
    void fileLoadingError(const QString& filePath, const QString& error_message);

    /**
     * @brief File loading cancelled signal
     *
     * @param filePath Path that was cancelled
     */
    void fileLoadingCancelled(const QString& filePath);

    /**
     * @brief Filter applied signal
     *
     * @param match_count Number of entries matching filter
     */
    void filterApplied(int match_count);

    /**
     * @brief Status update signal
     *
     * @param message Status message to display
     */
    void statusUpdate(const QString& message);

    /**
     * @brief Data buffering state changed signal
     *
     * @param buffering True if buffering is in progress
     */
    void bufferingStateChanged(bool buffering);

private slots:
    // Model slots (Observer pattern: Model notifies Presenter)
    void onModelFileLoaded(bool success, const QString& filePath, const QString& error_message);
    void onModelDataChanged();
    void onModelBufferingStateChanged(bool buffering);

    // View slots (View notifies Presenter of user actions)
    void onViewOpenFileRequested();
    void onViewFilterRequested(const LogFilterCriteria& filter);
    void onViewResetFilterRequested();
    void onViewWindowClosing();

private:
    // Mediator pattern components
    QPointer<LogModel> model_;
    QPointer<MainView> view_;

    // Settings
    SettingsManager* settings_manager_;

    // Current filter
    LogFilterCriteria current_filter_;

    // Current file
    QString current_file_path_;

    // Helper methods
    void connectModelSignals();
    void connectViewSignals();
    void disconnectModelSignals();
    void disconnectViewSignals();
    void updateStatusBar();
    void updateViewWithNewData();
};

#endif // MAINPRESENTER_H
