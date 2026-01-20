#include "MainPresenter.h"
#include "views/MainView.h"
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

    // Get match count
    int match_count = model_->totalEntryCount();
    // TODO: Access ParsedLogData for filtered count when API is exposed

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

    // Get window settings from view
    // WindowSettings settings = view_->getWindowSettings(); // TODO: Implement in View layer
    // settings_manager_->saveWindowSettings(settings);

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

    // For now, return total entry count
    // TODO: Access ParsedLogData for filtered count when API is exposed
    return model_->totalEntryCount();
}

QStringList MainPresenter::detectedLevels() const {
    if (!model_) {
        return QStringList();
    }

    // For now, return empty list
    // TODO: Access ParsedLogData for detected levels when API is exposed
    return QStringList();
}

QStringList MainPresenter::detectedTags() const {
    if (!model_) {
        return QStringList();
    }

    // For now, return empty list
    // TODO: Access ParsedLogData for detected tags when API is exposed
    return QStringList();
}

void MainPresenter::connectModelSignals() {
    if (!model_) {
        return;
    }

    // Connect model signals (Observer pattern)
    connect(model_.data(), &LogModel::fileLoaded,
            this, &MainPresenter::onModelFileLoaded);

    connect(model_.data(), &LogModel::dataChanged,
            this, &MainPresenter::onModelDataChanged);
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

    connect(view_, &MainView::displaySettingsRequested,
            this, &MainPresenter::onViewDisplaySettingsRequested);

    connect(view_, &MainView::windowClosing,
            this, &MainPresenter::onViewWindowClosing);
}

void MainPresenter::disconnectModelSignals() {
    if (!model_) {
        return;
    }

    disconnect(model_.data(), &LogModel::fileLoaded,
            this, &MainPresenter::onModelFileLoaded);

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

    disconnect(view_, &MainView::displaySettingsRequested,
            this, &MainPresenter::onViewDisplaySettingsRequested);

    disconnect(view_, &MainView::windowClosing,
            this, &MainPresenter::onViewWindowClosing);
}

void MainPresenter::onModelFileLoaded(bool success, const QString& filePath, const QString& error_message) {
    if (success) {
        // Get entry count
        int entry_count = model_->totalEntryCount();

        emit fileLoadingCompleted(filePath, entry_count);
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
    // Model data changed, update view
    updateViewWithNewData();
    updateStatusBar();
}

void MainPresenter::onViewOpenFileRequested() {
    // Open file dialog
    QString filePath = QFileDialog::getOpenFileName(
        view_.data(),
        "Open Log File",
        "", // Starting directory (empty = last used)
        "Log Files (*.log *.txt);;All Files (*.*)"
    );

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

void MainPresenter::onViewDisplaySettingsRequested(const ColorScheme& scheme) {
    // Apply color scheme
    model_->setColorScheme(scheme);

    // Save settings
    saveSettings();

    emit statusUpdate("Display settings updated");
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

    // Update view with new data from model
    // This will trigger view refresh through Qt signals
    // The view listens to model dataChanged signal
}
