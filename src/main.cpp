#include <QApplication>
#include <QDir>
#include <QDebug>
#include <QTranslator>
#include <QLibraryInfo>
#include <QIcon>
#include <QThreadPool>
#include "ui/MainWindow.h"
#include "core/DatabaseManager.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    app.setApplicationName("DARHO Learning Platform");
    app.setOrganizationName("DARHO");
    app.setOrganizationDomain("darho.com");
    app.setApplicationVersion("1.0.0");

    app.setAttribute(Qt::AA_EnableHighDpiScaling, true);
    app.setAttribute(Qt::AA_UseHighDpiPixmaps, true);
    app.setWindowIcon(QIcon(":/icons/logo.svg"));

    ConnectionConfig config;
    config.host              = "ep-ancient-term-ald0cxva.c-3.eu-central-1.aws.neon.tech";
    config.database          = "neondb";
    config.username          = "neondb_owner";
    config.password          = "npg_C6RkgvrBG5cS";
    config.sslMode           = "require";
    config.port              = 5432;
    config.maxConnections    = 1;
    config.connectionTimeout = 30;
    config.connectOptions    = "requiressl=1";

    const bool dbInitialized = DatabaseManager::instance().initialize(config);
    if (!dbInitialized) {
        qCritical() << "Failed to initialize database:" << DatabaseManager::instance().lastError();
    }

    MainWindow window;
    window.show();

    QObject::connect(&app, &QApplication::aboutToQuit, []() {
        DatabaseManager::instance().shutdown();
    });

    return app.exec();
}
