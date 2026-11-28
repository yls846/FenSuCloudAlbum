#pragma once

#include "Album/Album.h"

#include <QString>
#include <QList>

// Albums 表数据访问层
class AlbumRepository
{
public:
    static bool upsert(const Album &a);
    static bool remove(const QString &id);
    static bool rename(const QString &id, const QString &newName,
                       const QString &newRemotePath, const QString &newLocalPath);
    static bool setCover(const QString &id, const QString &coverMediaId);
    static bool setMediaCount(const QString &id, int count);

    static Album byId(const QString &id);
    static Album byName(const QString &name);
    static Album byRemotePath(const QString &remotePath);
    static QList<Album> all();

    static QVariantMap toVariant(const Album &a);

private:
    static Album fromQuery(class QSqlQuery &q);
};
