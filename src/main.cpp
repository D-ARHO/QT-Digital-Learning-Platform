#include <QApplication>
#include <QDir>
#include <QDebug>
#include <QTranslator>
#include <QLibraryInfo>
#include "ui/MainWindow.h"
#include "core/DatabaseManager.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // Set application metadata
    app.setApplicationName("DARHO Learning Platform");
    app.setOrganizationName("DARHO");
    app.setOrganizationDomain("darho.com");
    app.setApplicationVersion("1.0.0");

    // Enable high DPI scaling
    app.setAttribute(Qt::AA_EnableHighDpiScaling, true);
    app.setAttribute(Qt::AA_UseHighDpiPixmaps, true);

    // Set application icon
    app.setWindowIcon(QIcon(":/icons/logo.svg"));

    // Initialize database connection
    ConnectionConfig config;
    config.host = "ep-ancient-term-ald0cxva-pooler.c-3.eu-central-1.aws.neon.tech";
    config.database = "neondb";
    config.username = "neondb_owner";
    config.password = "npg_C6RkgvrBG5cS";
    config.sslMode = "require";
    config.port = 5432;
    config.maxConnections = 10;
    config.connectionTimeout = 30;

    if (!DatabaseManager::instance().initialize(config)) {
        qCritical() << "Failed to initialize database connection";
        // Continue anyway - we'll show error in UI
    }

    // Create and show main window
    MainWindow window;
    window.show();

    return app.exec();
}
