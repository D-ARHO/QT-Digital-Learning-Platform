#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QMutex>
#include <QThreadPool>
#include <QRunnable>
#include <QCache>
#include <QElapsedTimer>
#include <QTimer>
#include <QAtomicInt>
#include <functional>
#include <QMap>

struct ConnectionConfig {
    QString host;
    QString database;
    QString username;
    QString password;
    int port = 5432;
    QString sslMode = "require";
    int connectionTimeout = 30;
    int maxConnections = 1;
    QString connectOptions;
};

class DatabaseTask : public QRunnable {
public:
    using Callback = std::function<void(const QList<QMap<QString, QVariant>>&)>;
    DatabaseTask(const QString& query, const QVariantList& params, Callback callback);
    void run() override;

private:
    QString m_query;
    QVariantList m_params;
    Callback m_callback;
};

class DatabaseManager : public QObject {
    Q_OBJECT

public:
    static DatabaseManager& instance();
    ~DatabaseManager();

    bool initialize(const ConnectionConfig& config);
    void shutdown();
    bool isShuttingDown() const;

    QList<QMap<QString, QVariant>> executeQuery(const QString& query, const QVariantList& params = {});
    void executeAsync(const QString& query, const QVariantList& params,
                      std::function<void(const QList<QMap<QString, QVariant>>&)> callback = nullptr);

    bool isConnected() const;
    QString lastError() const;

    void setCacheEnabled(bool enabled);
    void clearCache();

signals:
    void connectionError(const QString& error);
    void queryExecuted(const QString& query, qint64 elapsedMs);
    void connectionStatusChanged(bool connected);

private:
    explicit DatabaseManager(QObject* parent = nullptr);
    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    QSqlDatabase getOrCreateConnection();
    void closeAllConnections();

    mutable QMutex m_mutex;
    ConnectionConfig m_config;
    QCache<QString, QList<QMap<QString, QVariant>>> m_queryCache;
    bool m_cacheEnabled = true;
    bool m_initialized = false;
    QAtomicInt m_shuttingDown{0};   // 0 = running, 1 = shutting down
    mutable QString m_lastError;
    QTimer* m_healthTimer = nullptr;

    // Track connection names per thread so we can close them cleanly
    QMutex m_connMutex;
    QList<QString> m_connectionNames;
};

#endif // DATABASEMANAGER_H
