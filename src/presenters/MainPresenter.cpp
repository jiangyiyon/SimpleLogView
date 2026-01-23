#include "MainPresenter.h"
#include "views/MainView.h"
#include "models/WindowSettings.h"
#include <QFileDialog>
#include <QMessageBox>

MainPresenter::MainPresenter(QObject* parent)
    : QObject(parent)
    , model_(new LogModel(this))
    , view_(nullptr)
    , current_file_path_("")
{
}

MainPresenter::~MainPresenter() {
    if (model_) {
        disconnectModelSignals();
    }
    if (view_) {
        disconnectViewSignals();
    }

    // Save settings when presenter is destroyed
    saveSettings();
}

void MainPresenter::setView(MainView* view) {
    if (!view) {
        qWarning() << "Attempted to set null view in MainPresenter";
        return;
    }

    if (view_) {
        disconnectViewSignals();
    }

    view_ = view;

    // Connect Model signals to Presenter slots (if not already connected)
    connectModelSignals();

    // Connect View signals to Presenter slots
    connectViewSignals();

    // Load saved settings
    loadSettings();

    // Update view with initial data
    updateViewWithNewData();
}

void MainPresenter::initialize(MainView* view) {
    if (!view) {
        qWarning() << "Attempted to initialize with null view in MainPresenter";
        return;
    }

    if (view_) {
        disconnectViewSignals();
    }

    view_ = view;

    // Set presenter reference in view (without establishing connections)
    view->setPresenter(this);

    // Connect all signals here (unified initialization)
    connectModelSignals();
    connectViewSignals();

    // Load saved settings
    loadSettings();

    // Update view with initial data
    updateViewWithNewData();
}

LogModel* MainPresenter::model() const {
    return model_.data();
}

void MainPresenter::openFile(const QString& filePath) {
    if (filePath.isEmpty()) {
        return;
    }

    // Check if already loading to prevent parallel loading
    if (model_->isLoading()) {
        emit statusUpdate("Another file is loading, please wait or cancel first");
        return;
    }

    current_file_path_ = filePath;

    // Emit unified loading state signal
    LoadingState state;
    state.started = true;
    state.filePath = filePath;
    state.statusMessage = QString("Loading file: %1").arg(filePath);
    emit loadingStateChanged(state);

    // Load file through model (async with lazy loading)
    model_->loadFile(filePath);
}

void MainPresenter::cancelFileLoading() {
    if (!model_->isLoading()) {
        emit statusUpdate("No file is currently loading");
        return;
    }

    if (model_->isCancelling()) {
        return;
    }

    // Cancel loading through model
    model_->cancelLoading();

    // Emit unified loading state signal
    LoadingState state;
    state.cancelled = true;
    state.filePath = current_file_path_;
    state.statusMessage = "File loading cancelled";
    emit loadingStateChanged(state);
}

void MainPresenter::applyFilter(const LogFilterCriteria& filter) {
    current_filter_ = filter;

    // Apply filter to model
    model_->applyFilter(filter);

    // Get match count - use rowCount which returns filtered count when filter is active
    int match_count = model_->rowCount();

    // Update status bar
    if (match_count == 0) {
        emit statusUpdate("No entries match the current filter");
    } else {
        emit statusUpdate(QString("Showing %1 entries").arg(match_count));
    }
}

void MainPresenter::resetFilter() {
    LogFilterCriteria empty_filter;
    empty_filter.level_filter_enabled = false;
    empty_filter.tag_filter_enabled = false;
    empty_filter.regex_filter_enabled = false;

    applyFilter(empty_filter);

    emit statusUpdate("Filter reset - showing all entries");
}

LogFilterCriteria MainPresenter::currentFilter() const {
    return current_filter_;
}

void MainPresenter::saveSettings() {
    if (!view_) {
        return;
    }

    // Save window geometry and state using individual methods
    SettingsManager::instance()->saveWindowGeometry(view_, "MainWindow");
    SettingsManager::instance()->saveWindowState(view_, "MainWindow");

    // Save color scheme
    if (model_ && model_->colorScheme()) {
        SettingsManager::instance()->saveColorScheme(*model_->colorScheme());
    }

    // Save last opened file
    if (!current_file_path_.isEmpty()) {
        SettingsManager::instance()->saveLastOpenedFile(current_file_path_);
    }

    emit statusUpdate("Settings saved");
}

void MainPresenter::loadSettings() {
    // Restore window geometry and state
    if (view_) {
        SettingsManager::instance()->restoreWindowGeometry(view_, "MainWindow");
        SettingsManager::instance()->restoreWindowState(view_, "MainWindow");
    }

    // Load color scheme
    ColorScheme scheme = SettingsManager::instance()->loadColorScheme();
    model_->setColorScheme(scheme);

    // Load last opened file
    QString last_file = SettingsManager::instance()->loadLastOpenedFile();

    if (!last_file.isEmpty()) {
        emit statusUpdate(QString("Last file: %1").arg(last_file));
        // Optionally auto-load last file
        // openFile(last_file); // Uncomment to auto-load
    }
}

void MainPresenter::resetToDefaults() {
    resetFilter();

    ColorScheme default_scheme;
    default_scheme.resetToDefaults();
    model_->setColorScheme(default_scheme);

    SettingsManager::instance()->resetToDefaults();

    emit statusUpdate("Reset to defaults");
}

int MainPresenter::totalEntryCount() const {
    return model_->totalEntryCount();
}

int MainPresenter::filteredEntryCount() const {
    if (!model_) {
        return 0;
    }

    // Use rowCount which correctly returns filtered count when filter is active,
    // and total count when no filter is applied
    return model_->rowCount();
}

QStringList MainPresenter::detectedLevels() const {
    if (!model_) {
        return QStringList();
    }

    // Get detected levels from model
    return model_->detectedLevels();
}

QStringList MainPresenter::detectedTags() const {
    if (!model_) {
        return QStringList();
    }

    // Get detected tags from model
    return model_->detectedTags();
}

void MainPresenter::connectModelSignals() {
    if (!model_) {
        return;
    }

    // Prevent duplicate connections
    if (model_connected_) {
        qDebug() << "Model signals already connected, skipping";
        return;
    }

    // Connect model signals (Observer pattern)
    // Use QueuedConnection for cross-thread safety
    QMetaObject::Connection conn1 = connect(model_.data(), &LogModel::fileLoaded,
            this, &MainPresenter::onModelFileLoaded, Qt::QueuedConnection);
    if (!conn1) {
        qCritical() << "Failed to connect LogModel::fileLoaded signal";
    }

    // Connect buffering state changed signal (cross-thread)
    QMetaObject::Connection conn2 = connect(model_.data(), &LogModel::bufferingStateChanged,
            this, &MainPresenter::onModelBufferingStateChanged, Qt::QueuedConnection);
    if (!conn2) {
        qCritical() << "Failed to connect LogModel::bufferingStateChanged signal";
    }

    // Use QueuedConnection to avoid recursive locking
    // setColorScheme() holds mutex_ and emits dataChanged
    // onModelDataChanged() calls detectedLevels() which also tries to acquire mutex_
    // QueuedConnection ensures the signal is processed in the next event loop,
    // after setColorScheme() has released the mutex
    QMetaObject::Connection conn3 = connect(model_.data(), &LogModel::dataChanged,
            this, &MainPresenter::onModelDataChanged,
            Qt::QueuedConnection);
    if (!conn3) {
        qCritical() << "Failed to connect LogModel::dataChanged signal";
    }

    model_connected_ = true;
    qDebug() << "Model signals connected to presenter";
}

void MainPresenter::connectViewSignals() {
    if (!view_) {
        return;
    }

    // Prevent duplicate connections
    if (view_connected_) {
        qDebug() << "View signals already connected, skipping";
        return;
    }

    // Connect presenter signals to view slots (same thread, AutoConnection)
    QMetaObject::Connection conn1 = connect(this, &MainPresenter::loadingStateChanged,
            view_, &MainView::onLoadingStateChanged);
    if (!conn1) {
        qCritical() << "Failed to connect MainPresenter::loadingStateChanged signal";
    }

    QMetaObject::Connection conn2 = connect(this, &MainPresenter::statusUpdate,
            view_, &MainView::onStatusUpdate);
    if (!conn2) {
        qCritical() << "Failed to connect MainPresenter::statusUpdate signal";
    }

    QMetaObject::Connection conn3 = connect(this, &MainPresenter::bufferingStateChanged,
            view_, &MainView::onBufferingStateChanged);
    if (!conn3) {
        qCritical() << "Failed to connect MainPresenter::bufferingStateChanged signal";
    }

    // Connect view signals to presenter slots (same thread, AutoConnection)
    QMetaObject::Connection conn4 = connect(view_, &MainView::openFileRequested,
            this, &MainPresenter::onViewOpenFileRequested);
    if (!conn4) {
        qCritical() << "Failed to connect MainView::openFileRequested signal";
    }

    QMetaObject::Connection conn5 = connect(view_, &MainView::filterRequested,
            this, &MainPresenter::onViewFilterRequested);
    if (!conn5) {
        qCritical() << "Failed to connect MainView::filterRequested signal";
    }

    QMetaObject::Connection conn6 = connect(view_, &MainView::resetFilterRequested,
            this, &MainPresenter::onViewResetFilterRequested);
    if (!conn6) {
        qCritical() << "Failed to connect MainView::resetFilterRequested signal";
    }

    QMetaObject::Connection conn7 = connect(view_, &MainView::windowClosing,
            this, &MainPresenter::onViewWindowClosing);
    if (!conn7) {
        qCritical() << "Failed to connect MainView::windowClosing signal";
    }

    view_connected_ = true;
    qDebug() << "View signals connected to presenter";
}

void MainPresenter::disconnectModelSignals() {
    if (!model_) {
        return;
    }

    // Only disconnect if currently connected
    if (!model_connected_) {
        return;
    }

    bool success = disconnect(model_.data(), &LogModel::fileLoaded,
            this, &MainPresenter::onModelFileLoaded);

    success &= disconnect(model_.data(), &LogModel::bufferingStateChanged,
            this, &MainPresenter::onModelBufferingStateChanged);

    success &= disconnect(model_.data(), &LogModel::dataChanged,
            this, &MainPresenter::onModelDataChanged);

    if (!success) {
        qWarning() << "Some model signal disconnections failed";
    }

    model_connected_ = false;
    qDebug() << "Model signals disconnected from presenter";
}

void MainPresenter::disconnectViewSignals() {
    if (!view_) {
        return;
    }

    // Only disconnect if currently connected
    if (!view_connected_) {
        return;
    }

    bool success = disconnect(this, &MainPresenter::loadingStateChanged,
            view_, &MainView::onLoadingStateChanged);

    success &= disconnect(this, &MainPresenter::statusUpdate,
            view_, &MainView::onStatusUpdate);

    success &= disconnect(this, &MainPresenter::bufferingStateChanged,
            view_, &MainView::onBufferingStateChanged);

    success &= disconnect(view_, &MainView::openFileRequested,
            this, &MainPresenter::onViewOpenFileRequested);

    success &= disconnect(view_, &MainView::filterRequested,
            this, &MainPresenter::onViewFilterRequested);

    success &= disconnect(view_, &MainView::resetFilterRequested,
            this, &MainPresenter::onViewResetFilterRequested);

    success &= disconnect(view_, &MainView::windowClosing,
            this, &MainPresenter::onViewWindowClosing);

    if (!success) {
        qWarning() << "Some view signal disconnections failed";
    }

    view_connected_ = false;
    qDebug() << "View signals disconnected from presenter";
}

void MainPresenter::onModelFileLoaded(bool success, const QString& filePath, const QString& error_message) {
    if (success) {
        // Get entry count
        int entry_count = model_->totalEntryCount();

        // Emit unified loading state signal
        LoadingState state;
        state.completed = true;
        state.filePath = filePath;
        state.entryCount = entry_count;
        state.statusMessage = QString("Loaded %1 entries from %2")
                                 .arg(entry_count)
                                 .arg(QFileInfo(filePath).fileName());
        emit loadingStateChanged(state);

        // Update view with new data (including filter options)
        // This ensures toolbar is enabled before we update the combo boxes
        updateViewWithNewData();
    } else {
        // Check if error message indicates cancellation
        if (error_message.contains("cancelled", Qt::CaseInsensitive)) {
            // File was cancelled by user
            LoadingState state;
            state.cancelled = true;
            state.filePath = filePath;
            state.statusMessage = "File loading cancelled";
            emit loadingStateChanged(state);
        } else {
            // Real error occurred
            LoadingState state;
            state.error = true;
            state.filePath = filePath;
            state.statusMessage = QString("Error loading file: %1").arg(error_message);
            emit loadingStateChanged(state);

            // Show error dialog
            QMessageBox::warning(nullptr, "File Loading Error",
                              QString("Failed to load file:\n%1\n\n%2")
                                  .arg(filePath)
                                  .arg(error_message),
                              QMessageBox::Ok);
        }
    }
}

void MainPresenter::onModelDataChanged() {
    // Model data changed, update status bar
    updateStatusBar();

    // Note: We don't call updateViewWithNewData() here because:
    // 1. setColorScheme() emits dataChanged, but color changes don't affect filter options
    // 2. filter operations already call updateViewWithNewData() directly in onModelFileLoaded()
    // 3. The view automatically refreshes through Qt's model/view signals
}

void MainPresenter::onModelBufferingStateChanged(bool buffering) {
    // Forward buffering state to view
    emit bufferingStateChanged(buffering);
}

void MainPresenter::onViewOpenFileRequested() {
    if (!view_) {
        qWarning() << "View is null in onViewOpenFileRequested";
        return;
    }

    qDebug() << "onViewOpenFileRequested called";

    // Open file dialog
    QString filePath = QFileDialog::getOpenFileName(
        view_.data(),
        "Open Log File",
        "", // Starting directory (empty = last used)
        "Log Files (*.log *.txt);;All Files (*.*)"
    );

    qDebug() << "Selected file:" << filePath;

    if (!filePath.isEmpty()) {
        openFile(filePath);
    }
}

void MainPresenter::onViewFilterRequested(const LogFilterCriteria& filter) {
    // Apply filter
    applyFilter(filter);
}

void MainPresenter::onViewResetFilterRequested() {
    // Reset filter
    resetFilter();
}

void MainPresenter::onViewWindowClosing() {
    // Save settings when window is closing
    saveSettings();
}

void MainPresenter::updateStatusBar() {
    int total = totalEntryCount();
    int filtered = filteredEntryCount();

    QString message;
    if (total == 0) {
        message = "No file loaded";
    } else if (filtered == total) {
        message = QString("Showing all %1 entries").arg(total);
    } else {
        message = QString("Showing %1 of %2 entries").arg(filtered).arg(total);
    }

    emit statusUpdate(message);
}

void MainPresenter::updateViewWithNewData() {
    if (!view_) {
        return;
    }

    // Update filter options (levels and tags)
    QStringList levels = detectedLevels();
    QStringList tags = detectedTags();
    view_->updateFilterOptions(levels, tags);

    // Update view with new data from model
    // This will trigger view refresh through Qt signals
    // The view listens to model dataChanged signal
}
