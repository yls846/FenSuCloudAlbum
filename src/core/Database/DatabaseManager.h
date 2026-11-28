#pragma once

#include <QObject>
#include <QString>
#include <QSqlDatabase>

// 单例数据库管理器：负责连接、建表、迁移、完整性检查
class DatabaseManager : public QObject
{
    Q_OBJECT
public:
    static DatabaseManager &instance();

    bool initialize(const QString &dbPath);
    QSqlDatabase database() const;
    QString connectionName() const { return m_connectionName; }
    bool isOpen() const { return m_open; }

    static constexpr int kSchemaVersion = 1;

private:
    explicit DatabaseManager(QObject *parent = nullptr);
    Q_DISABLE_COPY(DatabaseManager)

    bool createTables();
    bool runMigrations();
    bool checkIntegrity();

    QString m_connectionName;
    bool m_open = false;
};
