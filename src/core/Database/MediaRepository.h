#pragma once

#include "Album/Album.h"
#include "Media/Media.h"

#include <QString>
#include <QList>
#include <QDateTime>

// Media 表的数据访问层
class MediaRepository
{
public:
    static bool upsert(const Media &m);
    static bool insertIfAbsent(const Media &m, bool *inserted = nullptr);
    static bool update(const Media &m);
    static bool remove(const QString &id);
    static bool removeByAlbum(const QString &albumId);

    static Media byId(const QString &id);
    static QList<Media> all();                              // 按 date_taken 降序
    static QList<Media> byAlbum(const QString &albumId);
    static QList<Media> byStatus(const QString &status);
    static QList<Media> search(const QString &text);

    static bool setSyncStatus(const QString &id, const QString &status);
    static bool setSyncStatusByRemotePath(const QString &remotePath, const QString &status);
    static bool setThumbnailPath(const QString &id, const QString &path);
    static bool setDateTaken(const QString &id, const QDateTime &dt);
    static bool setAlbum(const QString &id, const QString &albumId);
    static bool updatePaths(const QString &id, const QString &localPath, const QString &remotePath);
    static bool setDimensions(const QString &id, int width, int height, int duration);
    static bool setFileSize(const QString &id, qint64 size);

    static int countByAlbum(const QString &albumId);
    static QStringList idsByAlbum(const QString &albumId);

    // 把一个 Media 行映射为 QVariantMap（供 QML 模型使用）
    static QVariantMap toVariant(const Media &m);

private:
    static Media fromQuery(class QSqlQuery &q);
};
