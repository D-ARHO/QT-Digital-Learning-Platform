#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>  // Add this
#include <QSqlQuery>      // Add this
#include <QSqlError>      // Add this
#include <QMutex>
#include <QWaitCondition>
#include <QThreadPool>
#include <QRunnable>
#include <QAtomicInt>
#include <QCache>
#include <QJsonObject>
#include <QElapsedTimer>
#include <QTimer>         // Add this
#include <functional>

struct ConnectionConfig {
    QString host;
    QString database;
    QString username;
    QString password;
    int port = 5432;
    QString sslMode = "require";
    int connectionTimeout = 30;
    int maxConnections = 10;
};

class DatabaseTask : public QRunnable {
public:
    using Callback = std::function<void(QSqlQuery&)>;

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

    // Synchronous queries
    QSqlQuery executeQuery(const QString& query, const QVariantList& params = {});
    QSqlQuery executeTransaction(const std::function<bool(QSqlDatabase&)>& operations);

    // Asynchronous queries
    void executeAsync(const QString& query, const QVariantList& params,
                      std::function<void(QSqlQuery&)> callback = nullptr);

    // Connection pool management
    QSqlDatabase getConnection();
    void releaseConnection(const QSqlDatabase& db);

    // Health check
    bool isConnected() const;
    QString lastError() const;

    // Query caching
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

    bool createConnectionPool();
    QString buildConnectionString(const ConnectionConfig& config) const;
    QSqlQuery executeWithRetry(const QString& query, const QVariantList& params, int retries = 3);

    QMutex m_mutex;
    QWaitCondition m_condition;
    QSqlDatabase m_primaryDb;
    QList<QSqlDatabase> m_connectionPool;
    QAtomicInt m_availableConnections;
    ConnectionConfig m_config;
    QCache<QString, QSqlQuery> m_queryCache;
    bool m_cacheEnabled = true;
    bool m_initialized = false;
    QString m_lastError;
    QTimer* m_healthTimer = nullptr;
};

#endif // DATABASEMANAGER_H
