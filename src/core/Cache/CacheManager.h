#pragma once

#include <QObject>
#include <QString>
#include <QHash>

// 缓存管理：统计、清理、索引。
class CacheManager : public QObject
{
    Q_OBJECT
public:
    explicit CacheManager(QObject *parent = nullptr);

    void setRootDir(const QString &dir);   // AppData/Cache

    Q_INVOKABLE qint64 totalSize();
    Q_INVOKABLE qint64 thumbnailsSize();
    Q_INVOKABLE void clearThumbnails();
    Q_INVOKABLE void clearTemp();
    Q_INVOKABLE void clearAll();

signals:
    void cleared(const QString &what);

private:
    qint64 dirSize(const QString &dir) const;
    void removeDirContents(const QString &dir);

    QString m_root;
};
