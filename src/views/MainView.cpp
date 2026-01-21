#include "MainView.h"
#include "ToolbarView.h"
#include "LogTableView.h"
#include "StatusView.h"
#include "ColorSettingsDialog.h"
#include "models/LogModel.h"
#include "presenters/MainPresenter.h"

#include <QMessageBox>
#include <QProgressBar>
#include <QLabel>
#include <QMovie>
#include <QApplication>
#include <QCloseEvent>
#include <QDebug>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QProgressDialog>
#include <QStatusBar>
#include <QTimer>

MainView::MainView(QWidget* parent)
    : QMainWindow(parent)
    , toolbar_view_(nullptr)
    , log_table_view_(nullptr)
    , status_view_(nullptr)
    , presenter_(nullptr)
    , is_loading_(false)
    , current_file_path_("")
    , loading_dialog_(nullptr)
{
    setupUI();
    setupLayouts();
}

MainView::~MainView() {
    // QPointer child components will automatically delete themselves
    // presenter_ is owned by main()
    // loading_dialog_ is owned by Qt object tree
}

void MainView::setPresenter(MainPresenter* presenter) {
    // Disconnect old presenter signals
    if (presenter_) {
        disconnect(presenter_, &MainPresenter::fileLoadingStarted,
                this, &MainView::onFileLoadingStarted);

        disconnect(presenter_, &MainPresenter::fileLoadingCompleted,
                this, &MainView::onFileLoadingCompleted);

        disconnect(presenter_, &MainPresenter::fileLoadingError,
                this, &MainView::onFileLoadingError);

        disconnect(presenter_, &MainPresenter::filterApplied,
                this, &MainView::onFilterApplied);

        disconnect(presenter_, &MainPresenter::statusUpdate,
                this, &MainView::onStatusUpdate);
    }

    // Store presenter pointer
    presenter_ = presenter;

    // IMPORTANT: Call presenter->setView() to establish bidirectional connection
    // This will call MainPresenter::connectViewSignals() internally
    if (presenter_) {
        presenter_->setView(this);
        qDebug() << "Presenter setView() called";
    }

    // Connect ToolbarView signals to MainView signals (forwarding pattern)
    if (toolbar_view_) {
        connect(toolbar_view_, &ToolbarView::openFileRequested,
                this, &MainView::openFileRequested);

        connect(toolbar_view_, &ToolbarView::filterRequested,
                this, &MainView::filterRequested);

        connect(toolbar_view_, &ToolbarView::resetFilterRequested,
                this, &MainView::resetFilterRequested);

        connect(toolbar_view_, &ToolbarView::displaySettingsRequested,
                this, &MainView::onDisplaySettingsRequested);

        qDebug() << "ToolbarView signals connected to MainView";
    }

    // Connect new presenter signals (Observer pattern)
    if (presenter_) {
        connectPresenterSignals();
        qDebug() << "Presenter connected to MainView";

        // Update view with initial data
        // This triggers dataChanged signal through presenter
    }
}

ToolbarView* MainView::toolbar() const {
    return toolbar_view_.data();
}

LogTableView* MainView::logTable() const {
    return log_table_view_.data();
}

StatusView* MainView::status() const {
    return status_view_.data();
}

QByteArray MainView::getWindowGeometry() const {
    return saveGeometry();
}

QByteArray MainView::getWindowState() const {
    return saveState();
}

void MainView::onFileLoadingStarted() {
    is_loading_ = true;

    // Show loading dialog
    if (!loading_dialog_) {
        loading_dialog_ = new QProgressDialog(this);  // Set parent for Qt object tree management
        loading_dialog_->setWindowTitle("Loading File");
        loading_dialog_->setWindowModality(Qt::WindowModal);
        loading_dialog_->setCancelButton(nullptr);
        loading_dialog_->setRange(0, 0);  // Indeterminate progress initially
        loading_dialog_->setAutoClose(false);
    }

    loading_dialog_->setLabelText("Loading file...");
    loading_dialog_->show();

    // Disable toolbar during loading
    if (toolbar_view_) {
        toolbar_view_->setEnabled(false);
    }
}

void MainView::onFileLoadingProgress(int lines_loaded, int total_lines) {
    if (total_lines > 0) {
        int percentage = static_cast<int>((static_cast<double>(lines_loaded) / total_lines) * 100);
        showLoadingProgress(QString("Loaded %1 of %2 lines").arg(lines_loaded).arg(total_lines),
            lines_loaded, total_lines);
        onStatusUpdate(QString("Loading: %1%").arg(percentage));
    }
}

void MainView::onFileLoadingCompleted(const QString& filePath, int entry_count) {
    is_loading_ = false;
    hideLoadingProgress();

    // Update status bar
    QString message = QString("Loaded %1 entries from %2")
                         .arg(entry_count)
                         .arg(QFileInfo(filePath).fileName());

    onStatusUpdate(message);

    // Enable toolbar
    if (toolbar_view_) {
        toolbar_view_->setEnabled(true);
    }

    // Show success message (brief)
    statusBar()->showMessage(message, 3000);

    // Optimize column widths after data is loaded (one-time expensive operation)
    if (log_table_view_) {
        log_table_view_->resizeColumnsToContents();
    }
}

void MainView::onFileLoadingError(const QString& filePath, const QString& error_message) {
    is_loading_ = false;
    hideLoadingProgress();

    // Enable toolbar
    if (toolbar_view_) {
        toolbar_view_->setEnabled(true);
    }

    // Show error in status bar
    QString message = QString("Error loading %1: %2")
                         .arg(filePath)
                         .arg(error_message);

    onStatusUpdate(message);

    // Also forward signal to presenter (it will show dialog)
    // This handles both status bar and QMessageBox
}

void MainView::onFilterApplied(int match_count) {
    // Update status bar
    QString message;
    if (match_count == 0) {
        message = "No entries match current filter";
    } else {
        message = QString("Showing %1 entries").arg(match_count);
    }

    onStatusUpdate(message);
}

void MainView::onStatusUpdate(const QString& message) {
    // Update status view
    if (status_view_) {
        status_view_->setMessage(message);
    }

    qDebug() << "Status:" << message;
}

void MainView::onBufferingStateChanged(bool buffering) {
    if (buffering) {
        // Show loading state during buffering
        showLoadingProgress("Processing filter...", 0, 0);
    } else {
        // Hide loading progress when buffering completes
        hideLoadingProgress();
    }
}

void MainView::onDisplaySettingsRequested() {
    // Get current color scheme from presenter
    if (!presenter_) {
        qWarning() << "Presenter is null, cannot open display settings";
        return;
    }

    const ColorScheme* current_scheme = presenter_->model()->colorScheme();
    if (!current_scheme) {
        qWarning() << "Current color scheme is null";
        return;
    }

    // Create and show color settings dialog
    ColorSettingsDialog dialog(*current_scheme, this);
    if (dialog.exec() == QDialog::Accepted) {
        // Apply new color scheme
        ColorScheme new_scheme = dialog.getColorScheme();
        presenter_->model()->setColorScheme(new_scheme);
        presenter_->saveSettings();
    }
}

void MainView::setupUI() {
    setWindowTitle("SimpleLogView");
    setMinimumSize(400, 300); // 50% of typical 800x600

    // Create child components
    toolbar_view_ = new ToolbarView(this);
    log_table_view_ = new LogTableView(this);
    status_view_ = new StatusView(this);
}

void MainView::setupLayouts() {
    // Create central widget for QMainWindow
    QWidget* central_widget = new QWidget(this);
    main_layout_ = new QVBoxLayout(central_widget);
    main_layout_->setContentsMargins(0, 0, 0, 0);
    main_layout_->setSpacing(0);

    // Top layout: toolbar
    top_layout_ = new QHBoxLayout();
    top_layout_->setContentsMargins(5, 5, 5, 5);
    top_layout_->setSpacing(5);
    top_layout_->addWidget(toolbar_view_.data());

    // Center layout: table view
    center_layout_ = new QVBoxLayout();
    center_layout_->setContentsMargins(0, 0, 0, 0);
    center_layout_->setSpacing(0);
    center_layout_->addWidget(log_table_view_.data());

    // Bottom layout: status bar
    bottom_layout_ = new QHBoxLayout();
    bottom_layout_->setContentsMargins(5, 5, 5, 5);
    bottom_layout_->setSpacing(5);
    bottom_layout_->addWidget(status_view_.data());

    // Add all layouts to main layout
    main_layout_->addLayout(top_layout_);
    main_layout_->addLayout(center_layout_, 1); // Stretch table
    main_layout_->addLayout(bottom_layout_);

    // Set central widget for QMainWindow
    setCentralWidget(central_widget);

    // Set size policy
    log_table_view_.data()->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void MainView::connectPresenterSignals() {
    if (!presenter_) {
        return;
    }

    // Connect presenter signals to view slots (Observer pattern)
    connect(presenter_, &MainPresenter::fileLoadingStarted,
            this, &MainView::onFileLoadingStarted);

    connect(presenter_, &MainPresenter::fileLoadingCompleted,
            this, &MainView::onFileLoadingCompleted);

    connect(presenter_, &MainPresenter::fileLoadingError,
            this, &MainView::onFileLoadingError);

    connect(presenter_, &MainPresenter::filterApplied,
            this, &MainView::onFilterApplied);

    connect(presenter_, &MainPresenter::statusUpdate,
            this, &MainView::onStatusUpdate);

    connect(presenter_, &MainPresenter::bufferingStateChanged,
            this, &MainView::onBufferingStateChanged);
}

void MainView::showLoadingProgress(const QString& message, int current, int total) {
    // Show loading in status bar
    if (status_view_) {
        status_view_->setMessage(message);
        status_view_->showProgress(current, total);
    }

    // Update loading dialog
    if (loading_dialog_) {
        loading_dialog_->setLabelText(message);

        // Set range if not set yet
        if (loading_dialog_->maximum() == 0 && total > 0) {
            loading_dialog_->setRange(0, total);
        }

        loading_dialog_->setValue(current);
        loading_dialog_->show();
    }
}

void MainView::hideLoadingProgress() {
    // Hide progress in status bar
    if (status_view_) {
        status_view_->hideProgress();
    }

    // Close loading dialog if visible
    if (loading_dialog_ && loading_dialog_->isVisible()) {
        loading_dialog_->close();
    }
}

// Override closeEvent to emit signal
void MainView::closeEvent(QCloseEvent* event) {
    emit windowClosing();
    QWidget::closeEvent(event);
}

// Override resizeEvent to handle DPI awareness
void MainView::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);

    // Note: DO NOT call resizeColumnsToContents() here as it's very expensive
    // The table view will automatically adjust columns due to:
    // - stretchLastSection is enabled in LogTableView
    // - Qt's layout system handles column resizing
}

void MainView::updateFilterOptions(const QStringList& levels, const QStringList& tags) {
    // Encapsulates internal toolbar update logic
    if (toolbar_view_) {
        toolbar_view_->updateLevelOptions(levels);
        toolbar_view_->updateTagOptions(tags);
    }
}

void MainView::setLogModel(LogModel* model) {
    // Encapsulates internal table view model assignment
    if (log_table_view_) {
        log_table_view_->setModel(model);
    }
}
