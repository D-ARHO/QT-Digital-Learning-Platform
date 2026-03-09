#include "DatabaseManager.h"
#include <QDebug>
#include <QThread>
#include <QTimer>
#include <QSqlDriver>
#include <QApplication>

DatabaseTask::DatabaseTask(const QString& query, const QVariantList& params, Callback callback)
    : m_query(query)
    , m_params(params)
    , m_callback(callback)
{
    setAutoDelete(true);
}

void DatabaseTask::run()
{
    QSqlQuery result = DatabaseManager::instance().executeQuery(m_query, m_params);

    if (m_callback) {
        QMetaObject::invokeMethod(qApp, [result, this]() {
            QSqlQuery copy = result;
            m_callback(copy);
        }, Qt::QueuedConnection);
    }
}

DatabaseManager::DatabaseManager(QObject* parent)
    : QObject(parent)
    , m_queryCache(100)
{
    qRegisterMetaType<QSqlQuery>("QSqlQuery");
}

DatabaseManager& DatabaseManager::instance()
{
    static DatabaseManager instance;
    return instance;
}

DatabaseManager::~DatabaseManager()
{
    shutdown();
}

bool DatabaseManager::initialize(const ConnectionConfig& config)
{
    QMutexLocker locker(&m_mutex);

    if (m_initialized) {
        qWarning() << "DatabaseManager already initialized";
        return true;
    }

    m_config = config;

    if (!QSqlDatabase::isDriverAvailable("QPSQL")) {
        m_lastError = "PostgreSQL driver not available";
        qCritical() << m_lastError;
        emit connectionError(m_lastError);
        return false;
    }

    // Create primary connection
    m_primaryDb = QSqlDatabase::addDatabase("QPSQL", "primary");
    m_primaryDb.setHostName(config.host);
    m_primaryDb.setDatabaseName(config.database);
    m_primaryDb.setUserName(config.username);
    m_primaryDb.setPassword(config.password);
    m_primaryDb.setPort(config.port);
    m_primaryDb.setConnectOptions(QString("connect_timeout=%1;sslmode=%2")
                                      .arg(config.connectionTimeout)
                                      .arg(config.sslMode));

    if (!m_primaryDb.open()) {
        m_lastError = m_primaryDb.lastError().text();
        qCritical() << "Failed to open primary database:" << m_lastError;
        emit connectionError(m_lastError);
        return false;
    }

    if (!createConnectionPool()) {
        return false;
    }

    m_initialized = true;
    emit connectionStatusChanged(true);

    // Start health check timer
    m_healthTimer = new QTimer(this);
    connect(m_healthTimer, &QTimer::timeout, [this]() {
        if (!isConnected()) {
            emit connectionStatusChanged(false);
            // Attempt reconnect
            QMetaObject::invokeMethod(this, [this]() {
                initialize(m_config);
            }, Qt::QueuedConnection);
        }
    });
    m_healthTimer->start(30000);

    qInfo() << "DatabaseManager initialized successfully";
    return true;
}

bool DatabaseManager::createConnectionPool()
{
    for (int i = 0; i < m_config.maxConnections; ++i) {
        QString connectionName = QString("pool_%1").arg(i);
        QSqlDatabase db = QSqlDatabase::cloneDatabase(m_primaryDb, connectionName);

        if (!db.open()) {
            qWarning() << "Failed to open pool connection" << i << ":" << db.lastError().text();
            continue;
        }

        // Configure for performance
        QSqlQuery query(db);
        query.exec("SET statement_timeout = '30s'");
        query.exec("SET lock_timeout = '10s'");
        query.exec("SET idle_in_transaction_session_timeout = '10s'");

        m_connectionPool.append(db);
    }

    m_availableConnections = m_connectionPool.size();
    qInfo() << "Created connection pool with" << m_connectionPool.size() << "connections";

    return !m_connectionPool.isEmpty();
}

QSqlDatabase DatabaseManager::getConnection()
{
    QMutexLocker locker(&m_mutex);

    while (m_availableConnections == 0) {
        if (!m_condition.wait(&m_mutex, 5000)) {
            qWarning() << "Timeout waiting for database connection";
            return QSqlDatabase();
        }
    }

    for (QSqlDatabase& db : m_connectionPool) {
        if (db.isOpen() && db.isValid()) {
            m_availableConnections--;
            return db;
        }
    }

    return QSqlDatabase();
}

void DatabaseManager::releaseConnection(const QSqlDatabase& db)
{
    QMutexLocker locker(&m_mutex);
    m_availableConnections++;
    m_condition.wakeOne();
}

QSqlQuery DatabaseManager::executeQuery(const QString& query, const QVariantList& params)
{
    QElapsedTimer timer;
    timer.start();

    if (m_cacheEnabled && params.isEmpty() && query.toUpper().startsWith("SELECT")) {
        QString cacheKey = query;
        if (m_queryCache.contains(cacheKey)) {
            qDebug() << "Cache hit for query:" << query.left(50);
            return *m_queryCache.object(cacheKey);
        }
    }

    QSqlDatabase db = getConnection();
    if (!db.isValid()) {
        qCritical() << "No valid database connection available";
        return QSqlQuery();
    }

    QSqlQuery sqlQuery(db);
    sqlQuery.prepare(query);

    for (int i = 0; i < params.size(); ++i) {
        sqlQuery.bindValue(i, params[i]);
    }

    bool success = sqlQuery.exec();

    if (!success) {
        m_lastError = sqlQuery.lastError().text();
        qCritical() << "Query failed:" << query.left(100) << "Error:" << m_lastError;
        emit connectionError(m_lastError);
    }

    if (success && m_cacheEnabled && params.isEmpty() && query.toUpper().startsWith("SELECT")) {
        m_queryCache.insert(query, new QSqlQuery(sqlQuery));
    }

    emit queryExecuted(query.left(50), timer.elapsed());

    releaseConnection(db);
    return sqlQuery;
}

void DatabaseManager::executeAsync(const QString& query, const QVariantList& params,
                                   std::function<void(QSqlQuery&)> callback)
{
    DatabaseTask* task = new DatabaseTask(query, params, callback);
    QThreadPool::globalInstance()->start(task);
}

QSqlQuery DatabaseManager::executeTransaction(const std::function<bool(QSqlDatabase&)>& operations)
{
    QSqlDatabase db = getConnection();
    if (!db.isValid()) {
        return QSqlQuery();
    }

    db.transaction();

    if (operations(db)) {
        db.commit();
    } else {
        db.rollback();
    }

    QSqlQuery result;
    releaseConnection(db);
    return result;
}

bool DatabaseManager::isConnected() const
{
    if (!m_initialized) return false;

    QSqlQuery query(const_cast<QSqlDatabase&>(m_primaryDb));
    return query.exec("SELECT 1");
}

QString DatabaseManager::lastError() const
{
    return m_lastError;
}

void DatabaseManager::setCacheEnabled(bool enabled)
{
    m_cacheEnabled = enabled;
    if (!enabled) {
        clearCache();
    }
}

void DatabaseManager::clearCache()
{
    m_queryCache.clear();
}

void DatabaseManager::shutdown()
{
    QMutexLocker locker(&m_mutex);

    if (m_healthTimer) {
        m_healthTimer->stop();
        delete m_healthTimer;
        m_healthTimer = nullptr;
    }

    QThreadPool::globalInstance()->waitForDone(5000);

    for (QSqlDatabase& db : m_connectionPool) {
        if (db.isOpen()) {
            QString name = db.connectionName();
            db.close();
            QSqlDatabase::removeDatabase(name);
        }
    }
    m_connectionPool.clear();

    if (m_primaryDb.isOpen()) {
        QString name = m_primaryDb.connectionName();
        m_primaryDb.close();
        QSqlDatabase::removeDatabase(name);
    }

    m_initialized = false;
    qInfo() << "DatabaseManager shut down";
}
