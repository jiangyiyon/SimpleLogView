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

    // Initialize with view (unified initialization interface)
    void initialize(MainView* view);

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

    /**
     * @brief Loading state information for unified loading signal
     */
    struct LoadingState {
        bool started{false};
        bool completed{false};
        bool cancelled{false};
        bool error{false};
        QString filePath;
        int entryCount{0};
        QString statusMessage;
    };

signals:
    /**
     * @brief Unified loading state changed signal
     *
     * @param state Loading state information
     *
     * Replaces fileLoadingStarted, fileLoadingCompleted,
     * fileLoadingCancelled, fileLoadingError to reduce signal emissions
     */
    void loadingStateChanged(const LoadingState& state);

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

    // Connection state tracking
    bool model_connected_{false};
    bool view_connected_{false};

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
