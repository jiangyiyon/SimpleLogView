/**
 * @file main.cpp
 * @brief Application entry point for SimpleLogView
 *
 * @details Initializes Qt application, configures high DPI scaling,
 * and creates main window with MVP architecture.
 *
 * @pattern None (Entry point)
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */

#include <QApplication>
#include <QGuiApplication>
#include <QStyleFactory>
#include <QDebug>
#include <memory>
#include "presenters/MainPresenter.h"
#include "views/MainView.h"

int main(int argc, char* argv[]) {
    // Create Qt Application
    QApplication app(argc, argv);

    // Configure Qt 6 High DPI scaling
    // Qt 6 enables high DPI scaling by default
    // Set rounding policy for fractional scaling factors
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough
    );

    // Set application metadata
    app.setApplicationName("SimpleLogView");
    app.setApplicationDisplayName("Simple Log Viewer");
    app.setOrganizationName("SimpleLogView");
    app.setApplicationVersion("1.0.0");

    qDebug() << "SimpleLogView starting...";
    qDebug() << "Qt Version:" << QT_VERSION_STR;
    qDebug() << "High DPI scaling: Enabled";

    // Create MVP components
    // Model is created within MainPresenter
    // Use shared_ptr for presenter, unique_ptr for view
    std::shared_ptr<MainPresenter> presenter = std::make_shared<MainPresenter>();
    std::unique_ptr<MainView> view = std::make_unique<MainView>();

    // Initialize presenter with view (unified initialization interface)
    // This establishes all bidirectional connections in one place
    presenter->initialize(view.get());

    // Get detected levels and tags from presenter
    // These will be empty if no file has been loaded yet
    QStringList levels = presenter->detectedLevels();
    QStringList tags = presenter->detectedTags();

    // Provide default filter options if none detected
    if (levels.isEmpty()) {
        levels = QStringList() << "INFO" << "DEBUG" << "WARNING" << "ERROR";
    }

    if (tags.isEmpty()) {
        tags = QStringList() << "Network" << "Database" << "Cache" << "UI";
    }

    // Update view with filter options
    view->updateFilterOptions(levels, tags);
    view->setLogModel(presenter->model());

    // Show window
    view->show();

    qDebug() << "MVP architecture initialized - showing main window";

    // Run application
    return app.exec();
}
