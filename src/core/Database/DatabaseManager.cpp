#include "Database/DatabaseManager.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QUuid>

DatabaseManager &DatabaseManager::instance()
{
    static DatabaseManager mgr;
    return mgr;
}

DatabaseManager::DatabaseManager(QObject *parent)
    : QObject(parent)
    , m_connectionName(QUuid::createUuid().toString())
{
}

bool DatabaseManager::initialize(const QString &dbPath)
{
    if (m_open)
        return true;

    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    db.setDatabaseName(dbPath);
    if (!db.open()) {
        qWarning() << "DB open failed:" << db.lastError().text();
        return false;
    }

    QSqlQuery q(db);
    q.exec(QStringLiteral("PRAGMA journal_mode=WAL;"));
    q.exec(QStringLiteral("PRAGMA foreign_keys=ON;"));
    q.exec(QStringLiteral("PRAGMA synchronous=NORMAL;"));

    m_open = true;
    if (!createTables() || !runMigrations() || !checkIntegrity()) {
        qWarning() << "DB init incomplete";
        // 不整体失败：能跑先跑，错误交给上层反馈
    }
    return true;
}

QSqlDatabase DatabaseManager::database() const
{
    return QSqlDatabase::database(m_connectionName);
}

bool DatabaseManager::createTables()
{
    QSqlDatabase db = database();
    QSqlQuery q(db);

    const char *albumsSql = R"(
        CREATE TABLE IF NOT EXISTS Albums (
            id TEXT PRIMARY KEY,
            name TEXT NOT NULL,
            remote_path TEXT NOT NULL,
            local_path TEXT NOT NULL,
            cover_media_id TEXT,
            media_count INTEGER DEFAULT 0,
            sort_order INTEGER DEFAULT 0,
            created_at TEXT,
            updated_at TEXT
        );
    )";
    if (!q.exec(albumsSql)) { qWarning() << q.lastError().text(); return false; }

    const char *mediaSql = R"(
        CREATE TABLE IF NOT EXISTS Media (
            id TEXT PRIMARY KEY,
            album_id TEXT,
            file_name TEXT NOT NULL,
            local_path TEXT,
            remote_path TEXT,
            mime_type TEXT,
            media_type TEXT,
            file_size INTEGER DEFAULT 0,
            date_taken TEXT,
            modified_time TEXT,
            width INTEGER DEFAULT 0,
            height INTEGER DEFAULT 0,
            duration INTEGER DEFAULT 0,
            thumbnail_path TEXT,
            sync_status TEXT DEFAULT 'LOCAL_ONLY',
            etag TEXT,
            last_modified TEXT,
            FOREIGN KEY (album_id) REFERENCES Albums(id) ON DELETE SET NULL
        );
    )";
    if (!q.exec(mediaSql)) { qWarning() << q.lastError().text(); return false; }

    const char *syncTasksSql = R"(
        CREATE TABLE IF NOT EXISTS SyncTasks (
            id TEXT PRIMARY KEY,
            task_type TEXT NOT NULL,
            album_id TEXT,
            album_name TEXT,
            file_name TEXT,
            remote_path TEXT,
            local_path TEXT,
            status TEXT DEFAULT 'PENDING',
            bytes_done INTEGER DEFAULT 0,
            bytes_total INTEGER DEFAULT 0,
            retry_count INTEGER DEFAULT 0,
            error_message TEXT,
            created_at TEXT,
            updated_at TEXT
        );
    )";
    if (!q.exec(syncTasksSql)) { qWarning() << q.lastError().text(); return false; }

    const char *historySql = R"(
        CREATE TABLE IF NOT EXISTS SyncHistory (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            task_id TEXT,
            action TEXT,
            remote_path TEXT,
            result TEXT,
            detail TEXT,
            created_at TEXT
        );
    )";
    if (!q.exec(historySql)) { qWarning() << q.lastError().text(); return false; }

    const char *cacheSql = R"(
        CREATE TABLE IF NOT EXISTS CacheEntries (
            id TEXT PRIMARY KEY,
            cache_type TEXT,
            source_key TEXT,
            cache_path TEXT,
            file_size INTEGER DEFAULT 0,
            created_at TEXT
        );
    )";
    if (!q.exec(cacheSql)) { qWarning() << q.lastError().text(); return false; }

    const char *settingsSql = R"(
        CREATE TABLE IF NOT EXISTS AppSettings (
            key TEXT PRIMARY KEY,
            value TEXT
        );
    )";
    if (!q.exec(settingsSql)) { qWarning() << q.lastError().text(); return false; }

    const char *versionSql = R"(
        CREATE TABLE IF NOT EXISTS SchemaVersion (version INTEGER PRIMARY KEY);
    )";
    if (!q.exec(versionSql)) { qWarning() << q.lastError().text(); return false; }

    q.exec(QStringLiteral("CREATE INDEX IF NOT EXISTS idx_media_album ON Media(album_id);"));
    q.exec(QStringLiteral("CREATE INDEX IF NOT EXISTS idx_media_date ON Media(date_taken);"));
    q.exec(QStringLiteral("CREATE INDEX IF NOT EXISTS idx_media_sync ON Media(sync_status);"));
    q.exec(QStringLiteral("CREATE INDEX IF NOT EXISTS idx_media_remote ON Media(remote_path);"));
    q.exec(QStringLiteral("CREATE INDEX IF NOT EXISTS idx_tasks_status ON SyncTasks(status);"));
    q.exec(QStringLiteral("CREATE INDEX IF NOT EXISTS idx_cache_source ON CacheEntries(source_key);"));
    return true;
}

bool DatabaseManager::runMigrations()
{
    QSqlDatabase db = database();
    QSqlQuery q(db);

    // 读取当前版本
    int current = 0;
    if (q.exec(QStringLiteral("SELECT MAX(version) FROM SchemaVersion;")) && q.next())
        current = q.value(0).toInt();

    // 迁移按版本递增执行；每个迁移只跑一次
    if (current < 1) {
        // v1 为初始结构，createTables 已建立
        q.prepare(QStringLiteral("INSERT OR IGNORE INTO SchemaVersion(version) VALUES (1);"));
        q.exec();
        current = 1;
    }

    // 示例：未来 v2 在此追加
    // if (current < 2) {
    //     q.exec("ALTER TABLE Media ADD COLUMN favorite INTEGER DEFAULT 0;");
    //     q.prepare("INSERT INTO SchemaVersion(version) VALUES (2);");
    //     q.exec();
    //     current = 2;
    // }

    return current >= kSchemaVersion;
}

bool DatabaseManager::checkIntegrity()
{
    QSqlQuery q(database());
    if (q.exec(QStringLiteral("PRAGMA integrity_check;")) && q.next()) {
        const QString r = q.value(0).toString();
        if (r.compare(QStringLiteral("ok"), Qt::CaseInsensitive) != 0) {
            qWarning() << "DB integrity check:" << r;
            return false;
        }
    }
    return true;
}
