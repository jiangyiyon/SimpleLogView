#include "MainPresenter.h"
#include "views/MainView.h"
#include "models/WindowSettings.h"
#include <QFileDialog>
#include <QMessageBox>

MainPresenter::MainPresenter(QObject* parent)
    : QObject(parent)
    , model_(new LogModel(this))
    , view_(nullptr)
    , settings_manager_(&SettingsManager::instance())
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
    if (view_) {
        disconnectViewSignals();
    }

    view_ = view;

    if (view_) {
        // Connect Model signals to Presenter slots
        connectModelSignals();

        // Connect View signals to Presenter slots
        connectViewSignals();

        // Load saved settings
        loadSettings();

        // Update view with initial data
        updateViewWithNewData();
    }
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

    // Emit loading started signal
    emit fileLoadingStarted();

    // Load file through model (async with lazy loading)
    model_->loadFile(filePath);

    // Update status bar
    emit statusUpdate(QString("Loading file: %1").arg(filePath));
}

void MainPresenter::cancelFileLoading() {
    if (!model_->isLoading()) {
        emit statusUpdate("No file is currently loading");
        return;
    }

    if (model_->isCancelling()) {
        emit statusUpdate("Already cancelling...");
        return;
    }

    // Cancel loading through model
    model_->cancelLoading();

    // Emit cancelled signal
    emit fileLoadingCancelled(current_file_path_);
    emit statusUpdate("File loading cancelled");
}

void MainPresenter::applyFilter(const LogFilterCriteria& filter) {
    current_filter_ = filter;

    // Apply filter to model
    model_->applyFilter(filter);

    // Get match count - use rowCount which returns filtered count when filter is active
    int match_count = model_->rowCount();

    // Emit filter applied signal
    emit filterApplied(match_count);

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
    settings_manager_->saveWindowGeometry(view_, "MainWindow");
    settings_manager_->saveWindowState(view_, "MainWindow");

    // Save color scheme
    if (model_ && model_->colorScheme()) {
        settings_manager_->saveColorScheme(*model_->colorScheme());
    }

    // Save last opened file
    if (!current_file_path_.isEmpty()) {
        settings_manager_->saveLastOpenedFile(current_file_path_);
    }

    emit statusUpdate("Settings saved");
}

void MainPresenter::loadSettings() {
    // Restore window geometry and state
    if (view_) {
        settings_manager_->restoreWindowGeometry(view_, "MainWindow");
        settings_manager_->restoreWindowState(view_, "MainWindow");
    }

    // Load color scheme
    ColorScheme scheme = settings_manager_->loadColorScheme();
    model_->setColorScheme(scheme);

    // Load last opened file
    QString last_file = settings_manager_->loadLastOpenedFile();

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

    settings_manager_->resetToDefaults();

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

    // Connect model signals (Observer pattern)
    connect(model_.data(), &LogModel::fileLoaded,
            this, &MainPresenter::onModelFileLoaded, Qt::QueuedConnection);

    // Connect buffering state changed signal
    connect(model_.data(), &LogModel::bufferingStateChanged,
            this, &MainPresenter::onModelBufferingStateChanged, Qt::QueuedConnection);

    // Use QueuedConnection to avoid recursive locking
    // setColorScheme() holds mutex_ and emits dataChanged
    // onModelDataChanged() calls detectedLevels() which also tries to acquire mutex_
    // QueuedConnection ensures the signal is processed in the next event loop,
    // after setColorScheme() has released the mutex
    connect(model_.data(), &LogModel::dataChanged,
            this, &MainPresenter::onModelDataChanged,
            Qt::QueuedConnection);
}

void MainPresenter::connectViewSignals() {
    if (!view_) {
        return;
    }

    // Connect view signals to presenter slots
    connect(view_, &MainView::openFileRequested,
            this, &MainPresenter::onViewOpenFileRequested);

    connect(view_, &MainView::filterRequested,
            this, &MainPresenter::onViewFilterRequested);

    connect(view_, &MainView::resetFilterRequested,
            this, &MainPresenter::onViewResetFilterRequested);

    connect(view_, &MainView::windowClosing,
            this, &MainPresenter::onViewWindowClosing);

    qDebug() << "View signals connected to presenter";
}

void MainPresenter::disconnectModelSignals() {
    if (!model_) {
        return;
    }

    disconnect(model_.data(), &LogModel::fileLoaded,
            this, &MainPresenter::onModelFileLoaded);

    disconnect(model_.data(), &LogModel::bufferingStateChanged,
            this, &MainPresenter::onModelBufferingStateChanged);

    disconnect(model_.data(), &LogModel::dataChanged,
            this, &MainPresenter::onModelDataChanged);
}

void MainPresenter::disconnectViewSignals() {
    if (!view_) {
        return;
    }

    disconnect(view_, &MainView::openFileRequested,
            this, &MainPresenter::onViewOpenFileRequested);

    disconnect(view_, &MainView::filterRequested,
            this, &MainPresenter::onViewFilterRequested);

    disconnect(view_, &MainView::resetFilterRequested,
            this, &MainPresenter::onViewResetFilterRequested);

    disconnect(view_, &MainView::windowClosing,
            this, &MainPresenter::onViewWindowClosing);
}

void MainPresenter::onModelFileLoaded(bool success, const QString& filePath, const QString& error_message) {
    if (success) {
        // Get entry count
        int entry_count = model_->totalEntryCount();

        // Emit file loading completed signal first (this will enable toolbar)
        emit fileLoadingCompleted(filePath, entry_count);

        // Then update view with new data (including filter options)
        // This ensures toolbar is enabled before we update the combo boxes
        updateViewWithNewData();

        emit statusUpdate(QString("Loaded %1 entries from %2")
                      .arg(entry_count)
                      .arg(QFileInfo(filePath).fileName()));
    } else {
        // Check if error message indicates cancellation
        if (error_message.contains("cancelled", Qt::CaseInsensitive)) {
            // File was cancelled by user
            emit fileLoadingCancelled(filePath);
            emit statusUpdate("File loading cancelled");
        } else {
            // Real error occurred
            emit fileLoadingError(filePath, error_message);
            emit statusUpdate(QString("Error loading file: %1").arg(error_message));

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
