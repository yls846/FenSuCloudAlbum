#include "Database/AlbumRepository.h"
#include "Database/DatabaseManager.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QUuid>
#include <QVariantMap>

static QSqlDatabase db()
{
    return DatabaseManager::instance().database();
}

Album AlbumRepository::fromQuery(QSqlQuery &q)
{
    Album a;
    a.id = q.value(QStringLiteral("id")).toString();
    a.name = q.value(QStringLiteral("name")).toString();
    a.remotePath = q.value(QStringLiteral("remote_path")).toString();
    a.localPath = q.value(QStringLiteral("local_path")).toString();
    a.coverMediaId = q.value(QStringLiteral("cover_media_id")).toString();
    a.mediaCount = q.value(QStringLiteral("media_count")).toInt();
    a.sortOrder = q.value(QStringLiteral("sort_order")).toInt();
    a.createdAt = QDateTime::fromString(q.value(QStringLiteral("created_at")).toString(), Qt::ISODate);
    a.updatedAt = QDateTime::fromString(q.value(QStringLiteral("updated_at")).toString(), Qt::ISODate);
    return a;
}

bool AlbumRepository::upsert(const Album &a)
{
    QSqlQuery q(db());
    q.prepare(QStringLiteral(R"(
        INSERT INTO Albums (id, name, remote_path, local_path, cover_media_id, media_count,
                            sort_order, created_at, updated_at)
        VALUES (:id, :name, :remote, :local, :cover, :count, :sort, :created, :updated)
        ON CONFLICT(id) DO UPDATE SET
            name=excluded.name,
            remote_path=excluded.remote_path,
            local_path=excluded.local_path,
            cover_media_id=excluded.cover_media_id,
            media_count=excluded.media_count,
            sort_order=excluded.sort_order,
            updated_at=excluded.updated_at
    )"));
    q.bindValue(QStringLiteral(":id"), a.id);
    q.bindValue(QStringLiteral(":name"), a.name);
    q.bindValue(QStringLiteral(":remote"), a.remotePath);
    q.bindValue(QStringLiteral(":local"), a.localPath);
    q.bindValue(QStringLiteral(":cover"), a.coverMediaId);
    q.bindValue(QStringLiteral(":count"), a.mediaCount);
    q.bindValue(QStringLiteral(":sort"), a.sortOrder);
    const QString now = QDateTime::currentDateTime().toString(Qt::ISODate);
    q.bindValue(QStringLiteral(":created"), a.createdAt.isValid() ? a.createdAt.toString(Qt::ISODate) : now);
    q.bindValue(QStringLiteral(":updated"), now);
    if (!q.exec()) {
        qWarning() << "album upsert failed:" << q.lastError().text();
        return false;
    }
    return true;
}

bool AlbumRepository::remove(const QString &id)
{
    QSqlQuery q(db());
    q.prepare(QStringLiteral("DELETE FROM Albums WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), id);
    if (!q.exec()) {
        qWarning() << "album remove failed:" << q.lastError().text();
        return false;
    }
    return true;
}

bool AlbumRepository::rename(const QString &id, const QString &newName,
                             const QString &newRemotePath, const QString &newLocalPath)
{
    QSqlQuery q(db());
    q.prepare(QStringLiteral("UPDATE Albums SET name = :name, remote_path = :remote, local_path = :local WHERE id = :id"));
    q.bindValue(QStringLiteral(":name"), newName);
    q.bindValue(QStringLiteral(":remote"), newRemotePath);
    q.bindValue(QStringLiteral(":local"), newLocalPath);
    q.bindValue(QStringLiteral(":id"), id);
    return q.exec();
}

bool AlbumRepository::setCover(const QString &id, const QString &coverMediaId)
{
    QSqlQuery q(db());
    q.prepare(QStringLiteral("UPDATE Albums SET cover_media_id = :cover WHERE id = :id"));
    q.bindValue(QStringLiteral(":cover"), coverMediaId);
    q.bindValue(QStringLiteral(":id"), id);
    return q.exec();
}

bool AlbumRepository::setMediaCount(const QString &id, int count)
{
    QSqlQuery q(db());
    q.prepare(QStringLiteral("UPDATE Albums SET media_count = :count WHERE id = :id"));
    q.bindValue(QStringLiteral(":count"), count);
    q.bindValue(QStringLiteral(":id"), id);
    return q.exec();
}

Album AlbumRepository::byId(const QString &id)
{
    QSqlQuery q(db());
    q.prepare(QStringLiteral("SELECT * FROM Albums WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), id);
    if (q.exec() && q.next())
        return fromQuery(q);
    return Album{};
}

Album AlbumRepository::byName(const QString &name)
{
    QSqlQuery q(db());
    q.prepare(QStringLiteral("SELECT * FROM Albums WHERE name = :name"));
    q.bindValue(QStringLiteral(":name"), name);
    if (q.exec() && q.next())
        return fromQuery(q);
    return Album{};
}

Album AlbumRepository::byRemotePath(const QString &remotePath)
{
    QSqlQuery q(db());
    q.prepare(QStringLiteral("SELECT * FROM Albums WHERE remote_path = :path"));
    q.bindValue(QStringLiteral(":path"), remotePath);
    if (q.exec() && q.next())
        return fromQuery(q);
    return Album{};
}

QList<Album> AlbumRepository::all()
{
    QList<Album> out;
    QSqlQuery q(db());
    if (!q.exec(QStringLiteral("SELECT * FROM Albums ORDER BY sort_order ASC, name ASC"))) {
        qWarning() << "albums all failed:" << q.lastError().text();
        return out;
    }
    while (q.next())
        out.append(fromQuery(q));
    return out;
}

QVariantMap AlbumRepository::toVariant(const Album &a)
{
    QVariantMap map;
    map[QStringLiteral("id")] = a.id;
    map[QStringLiteral("name")] = a.name;
    map[QStringLiteral("remotePath")] = a.remotePath;
    map[QStringLiteral("localPath")] = a.localPath;
    map[QStringLiteral("coverMediaId")] = a.coverMediaId;
    map[QStringLiteral("mediaCount")] = a.mediaCount;
    map[QStringLiteral("countLabel")] = QObject::tr("%1 项内容").arg(a.mediaCount);
    return map;
}
