/**
 * @file main.cpp
 * @brief Application entry point for SimpleLogView
 *
 * @details Initializes Qt application, configures high DPI scaling,
 * and creates the main window with MVP architecture.
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */

#include <QApplication>
#include <QGuiApplication>
#include <QStyleFactory>
#include <QDebug>

/**
 * @brief 应用程序主入口，初始化Qt应用程序并配置基本参数
 * 
 * 负责：
 * 1. 创建Qt应用程序实例
 * 2. 配置高DPI缩放策略
 * 3. 设置应用程序元数据(名称、版本等)
 * 4. 配置UI风格和Hi-DPI图标支持
 * 
 * @param argc 命令行参数数量
 * @param argv 命令行参数数组
 * @return int 应用程序退出码，0表示成功
 * 
 * @note 当前为基础阶段实现，仅完成框架初始化
 * @todo 后续需实现MainPresenter和MainView的创建与初始化
 */
int main(int argc, char* argv[]) {
    // Create Qt Application
    QApplication app(argc, argv);

    // Configure Qt 6 High DPI scaling
    // Qt 6 enables high DPI scaling by default, but we configure
    // the rounding policy for fractional scaling factors
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough
    );

    // Set application metadata
    app.setApplicationName("SimpleLogView");
    app.setApplicationDisplayName("Simple Log Viewer");
    app.setOrganizationName("SimpleLogView");
    app.setApplicationVersion("1.0.0");

    // Optional: Set application style
    app.setStyle(QStyleFactory::create("Fusion"));

    // Enable Hi-DPI icons
    app.setAttribute(Qt::AA_UseHighDpiPixmaps);

    qDebug() << "SimpleLogView starting...";
    qDebug() << "Qt Version:" << QT_VERSION_STR;
    qDebug() << "High DPI scaling: Enabled";

    // TODO: Create MainPresenter and MainView
    // This will be implemented in Phase 2 (Foundational tasks)
    // For now, just exit the application
    qDebug() << "Foundation phase complete - ready for MVP implementation";

    // Temporary: Exit with success
    // In Phase 3 (User Story 1), this will be replaced with:
    // MainPresenter* presenter = new MainPresenter();
    // MainView* view = new MainView();
    // presenter->initialize(model, view, settings);
    // view->show();
    // return app.exec();

    return 0;
}
