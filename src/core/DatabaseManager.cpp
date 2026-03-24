#include "DatabaseManager.h"
#include <QDebug>
#include <QThread>
#include <QTimer>
#include <QApplication>
#include <QSqlRecord>
#include <QSqlDriver>
#include <QDateTime>
#include <QCoreApplication>
#include <QThreadPool>
#include <QMetaObject>

// ---------------------------------------------------------------------------
// DatabaseTask
// ---------------------------------------------------------------------------

DatabaseTask::DatabaseTask(const QString& query, const QVariantList& params, Callback callback)
    : m_query(query), m_params(params), m_callback(callback)
{
    setAutoDelete(true);
}

void DatabaseTask::run()
{
    if (QCoreApplication::closingDown() || DatabaseManager::instance().isShuttingDown())
        return;

    QList<QMap<QString, QVariant>> results =
        DatabaseManager::instance().executeQuery(m_query, m_params);

    if (m_callback && !QCoreApplication::closingDown() && !DatabaseManager::instance().isShuttingDown()) {
        auto cb = m_callback;
        QMetaObject::invokeMethod(qApp, [results, cb]() {
            if (!QCoreApplication::closingDown())
                cb(results);
        }, Qt::QueuedConnection);
    }
}

// ---------------------------------------------------------------------------
// DatabaseManager
// ---------------------------------------------------------------------------

DatabaseManager::DatabaseManager(QObject* parent)
    : QObject(parent)
    , m_queryCache(100)
{
}

DatabaseManager& DatabaseManager::instance()
{
    static DatabaseManager inst;
    return inst;
}

DatabaseManager::~DatabaseManager()
{
    shutdown();
}

bool DatabaseManager::isShuttingDown() const
{
    return m_shuttingDown.loadAcquire() != 0;
}

// ---------------------------------------------------------------------------
bool DatabaseManager::initialize(const ConnectionConfig& config)
{
    QMutexLocker locker(&m_mutex);

    if (m_initialized) {
        qWarning() << "DatabaseManager already initialized";
        return true;
    }

    if (!QSqlDatabase::isDriverAvailable("QPSQL")) {
        m_lastError = "PostgreSQL driver not available";
        qCritical() << m_lastError;
        emit connectionError(m_lastError);
        return false;
    }

    m_config = config;
    m_shuttingDown.storeRelease(0);

    // ---------- test connection ----------
    const QString testName =
        "dbmgr_test_" + QString::number(QDateTime::currentMSecsSinceEpoch());

    bool ok = false;
    {
        QSqlDatabase testDb = QSqlDatabase::addDatabase("QPSQL", testName);
        testDb.setHostName(config.host);
        testDb.setDatabaseName(config.database);
        testDb.setUserName(config.username);
        testDb.setPassword(config.password);
        testDb.setPort(config.port);

        QString opts = QString("connect_timeout=%1;sslmode=%2")
                           .arg(config.connectionTimeout)
                           .arg(config.sslMode);
        if (!config.connectOptions.isEmpty())
            opts += ";" + config.connectOptions;
        testDb.setConnectOptions(opts);

        if (testDb.open()) {
            QSqlQuery q(testDb);
            q.exec("SELECT 1");
            testDb.close();
            ok = true;
        } else {
            m_lastError = testDb.lastError().text();
            qCritical() << "DB test connection failed:" << m_lastError;
        }
    }
    QSqlDatabase::removeDatabase(testName);

    if (!ok) {
        emit connectionError(m_lastError);
        return false;
    }

    m_initialized = true;
    emit connectionStatusChanged(true);

    // ── Health check timer ───────────────────────────────────────────────
    // Pings every 4 minutes to keep Neon from suspending (it sleeps after 5).
    // Uses the main thread's actual named connection, not a phantom "ping" name.
    m_healthTimer = new QTimer(this);
    connect(m_healthTimer, &QTimer::timeout, this, [this]() {
        if (!m_initialized || isShuttingDown()) return;

        const QString connName =
            QString("dbmgr_%1").arg(reinterpret_cast<quintptr>(QThread::currentThreadId()));

        bool alive = false;
        if (QSqlDatabase::contains(connName)) {
            QSqlDatabase db = QSqlDatabase::database(connName, false);
            if (db.isOpen()) {
                QSqlQuery q(db);
                alive = q.exec("SELECT 1");
            }
        } else {
            // No connection yet on main thread — create one now
            QSqlDatabase db = getOrCreateConnection();
            alive = db.isOpen();
        }

        // Only notify on state change to avoid spamming the UI
        if (!alive)
            emit connectionStatusChanged(false);
    });

    // Fire once immediately (singleShot, after event loop starts) to warm up
    // the main thread connection so the first user query isn't cold
    QTimer::singleShot(100, this, [this]() {
        if (!m_initialized || isShuttingDown()) return;
        QSqlDatabase db = getOrCreateConnection();
        if (db.isOpen()) {
            QSqlQuery q(db);
            q.exec("SELECT 1");
            qDebug() << "Main thread DB connection warmed up";
        }
    });

    m_healthTimer->start(4 * 60 * 1000); // 4 minutes

    qInfo() << "DatabaseManager initialized successfully";
    return true;
}

// ---------------------------------------------------------------------------
QSqlDatabase DatabaseManager::getOrCreateConnection()
{
    if (!m_initialized || isShuttingDown())
        return {};

    const QString connName =
        QString("dbmgr_%1").arg(reinterpret_cast<quintptr>(QThread::currentThreadId()));

    if (QSqlDatabase::contains(connName)) {
        QSqlDatabase db = QSqlDatabase::database(connName, false);
        if (db.isOpen() && db.isValid())
            return db;
        // Stale — remove and recreate
        QSqlDatabase::removeDatabase(connName);
    }

    QSqlDatabase db = QSqlDatabase::addDatabase("QPSQL", connName);
    db.setHostName(m_config.host);
    db.setDatabaseName(m_config.database);
    db.setUserName(m_config.username);
    db.setPassword(m_config.password);
    db.setPort(m_config.port);

    QString opts = QString("connect_timeout=%1;sslmode=%2")
                       .arg(m_config.connectionTimeout)
                       .arg(m_config.sslMode);
    if (!m_config.connectOptions.isEmpty())
        opts += ";" + m_config.connectOptions;
    db.setConnectOptions(opts);

    if (!db.open()) {
        qCritical() << "Failed to open DB connection for thread:" << db.lastError().text();
        QSqlDatabase::removeDatabase(connName);
        return {};
    }

    // Performance settings
    {
        QSqlQuery q(db);
        q.exec("SET statement_timeout = '30s'");
        q.exec("SET lock_timeout = '10s'");
        q.exec("SET idle_in_transaction_session_timeout = '60s'");
        // Keep-alive settings to prevent Neon from dropping idle connections
        q.exec("SET tcp_keepalives_idle = 60");
        q.exec("SET tcp_keepalives_interval = 10");
        q.exec("SET tcp_keepalives_count = 3");
    }

    {
        QMutexLocker lk(&m_connMutex);
        if (!m_connectionNames.contains(connName))
            m_connectionNames.append(connName);
    }

    qDebug() << "Created DB connection" << connName;
    return db;
}

// ---------------------------------------------------------------------------
QList<QMap<QString, QVariant>> DatabaseManager::executeQuery(
    const QString& query, const QVariantList& params)
{
    if (!m_initialized || isShuttingDown())
        return {};

    QElapsedTimer timer;
    timer.start();

    const bool isSelect = query.trimmed().toUpper().startsWith("SELECT");
    if (m_cacheEnabled && params.isEmpty() && isSelect) {
        QMutexLocker lk(&m_mutex);
        if (m_queryCache.contains(query))
            return *m_queryCache.object(query);
    }

    QSqlDatabase db = getOrCreateConnection();
    if (!db.isValid() || !db.isOpen()) {
        qCritical() << "No valid DB connection in thread" << QThread::currentThreadId();
        return {};
    }

    QSqlQuery sqlQuery(db);
    sqlQuery.prepare(query);
    for (int i = 0; i < params.size(); ++i)
        sqlQuery.bindValue(i, params[i]);

    QList<QMap<QString, QVariant>> results;
    const bool success = sqlQuery.exec();

    if (success) {
        QSqlRecord rec = sqlQuery.record();
        const int cols = rec.count();
        while (sqlQuery.next()) {
            QMap<QString, QVariant> row;
            for (int i = 0; i < cols; ++i)
                row[rec.fieldName(i)] = sqlQuery.value(i);
            results.append(row);
        }

        if (m_cacheEnabled && params.isEmpty() && isSelect) {
            QMutexLocker lk(&m_mutex);
            m_queryCache.insert(query, new QList<QMap<QString, QVariant>>(results));
        }
    } else {
        const QString err = sqlQuery.lastError().text();
        {
            QMutexLocker lk(&m_mutex);
            m_lastError = err;
        }
        qCritical() << "Query failed:" << query.left(100);
        qCritical() << "Error:" << err;
        QMetaObject::invokeMethod(this, [this, err]() {
            emit connectionError(err);
        }, Qt::QueuedConnection);
    }

    const qint64 elapsed = timer.elapsed();
    QMetaObject::invokeMethod(this, [this, query, elapsed]() {
        emit queryExecuted(query.left(50), elapsed);
    }, Qt::QueuedConnection);

    return results;
}

// ---------------------------------------------------------------------------
void DatabaseManager::executeAsync(const QString& query, const QVariantList& params,
                                   std::function<void(const QList<QMap<QString, QVariant>>&)> callback)
{
    if (!m_initialized || isShuttingDown())
        return;

    auto* task = new DatabaseTask(query, params, callback);
    QThreadPool::globalInstance()->start(task);
}

// ---------------------------------------------------------------------------
bool DatabaseManager::isConnected() const
{
    if (!m_initialized || isShuttingDown()) return false;

    const QString connName =
        QString("dbmgr_%1").arg(reinterpret_cast<quintptr>(QThread::currentThreadId()));

    if (!QSqlDatabase::contains(connName)) return false;

    QSqlDatabase db = QSqlDatabase::database(connName, false);
    if (!db.isOpen()) return false;

    QSqlQuery q(db);
    return q.exec("SELECT 1");
}

// ---------------------------------------------------------------------------
QString DatabaseManager::lastError() const
{
    QMutexLocker lk(&m_mutex);
    return m_lastError;
}

void DatabaseManager::setCacheEnabled(bool enabled)
{
    QMutexLocker lk(&m_mutex);
    m_cacheEnabled = enabled;
    if (!enabled) m_queryCache.clear();
}

void DatabaseManager::clearCache()
{
    QMutexLocker lk(&m_mutex);
    m_queryCache.clear();
}

// ---------------------------------------------------------------------------
void DatabaseManager::closeAllConnections()
{
    QMutexLocker lk(&m_connMutex);
    for (const QString& name : qAsConst(m_connectionNames)) {
        if (QSqlDatabase::contains(name)) {
            {
                QSqlDatabase db = QSqlDatabase::database(name, false);
                if (db.isOpen())
                    db.close();
            }
            QSqlDatabase::removeDatabase(name);
        }
    }
    m_connectionNames.clear();
}

// ---------------------------------------------------------------------------
void DatabaseManager::shutdown()
{
    if (m_shuttingDown.testAndSetAcquire(0, 1) == false)
        return;

    qDebug() << "DatabaseManager shutdown initiated...";

    {
        QMutexLocker lk(&m_mutex);
        if (!m_initialized) return;

        if (m_healthTimer) {
            m_healthTimer->stop();
            m_healthTimer->deleteLater();
            m_healthTimer = nullptr;
        }
        m_initialized = false;
        m_queryCache.clear();
    }

    qDebug() << "Waiting for thread pool...";
    QThreadPool::globalInstance()->waitForDone(5000);

    closeAllConnections();

    qInfo() << "DatabaseManager shut down complete";
}
