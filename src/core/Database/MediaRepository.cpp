#include "Database/MediaRepository.h"
#include "Database/DatabaseManager.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QUuid>
#include <QVariantMap>

Media MediaRepository::fromQuery(QSqlQuery &q)
{
    Media m;
    m.id = q.value(QStringLiteral("id")).toString();
    m.albumId = q.value(QStringLiteral("album_id")).toString();
    m.fileName = q.value(QStringLiteral("file_name")).toString();
    m.localPath = q.value(QStringLiteral("local_path")).toString();
    m.remotePath = q.value(QStringLiteral("remote_path")).toString();
    m.mimeType = q.value(QStringLiteral("mime_type")).toString();
    m.mediaType = q.value(QStringLiteral("media_type")).toString();
    m.fileSize = q.value(QStringLiteral("file_size")).toLongLong();
    m.dateTaken = QDateTime::fromString(q.value(QStringLiteral("date_taken")).toString(), Qt::ISODate);
    m.modifiedTime = QDateTime::fromString(q.value(QStringLiteral("modified_time")).toString(), Qt::ISODate);
    m.width = q.value(QStringLiteral("width")).toInt();
    m.height = q.value(QStringLiteral("height")).toInt();
    m.duration = q.value(QStringLiteral("duration")).toInt();
    m.thumbnailPath = q.value(QStringLiteral("thumbnail_path")).toString();
    m.syncStatus = q.value(QStringLiteral("sync_status")).toString();
    m.etag = q.value(QStringLiteral("etag")).toString();
    m.lastModified = q.value(QStringLiteral("last_modified")).toString();
    if (!m.isVideo() && m.mediaType == QLatin1String("unknown"))
        m.mediaType = MediaUtils::mediaTypeFromMime(m.mimeType);
    return m;
}

static QSqlDatabase db()
{
    return DatabaseManager::instance().database();
}

bool MediaRepository::upsert(const Media &m)
{
    QSqlQuery q(db());
    q.prepare(QStringLiteral(R"(
        INSERT INTO Media (id, album_id, file_name, local_path, remote_path, mime_type,
                           media_type, file_size, date_taken, modified_time, width, height,
                           duration, thumbnail_path, sync_status, etag, last_modified)
        VALUES (:id, :album_id, :file_name, :local_path, :remote_path, :mime_type,
                :media_type, :file_size, :date_taken, :modified_time, :width, :height,
                :duration, :thumbnail_path, :sync_status, :etag, :last_modified)
        ON CONFLICT(id) DO UPDATE SET
            album_id=excluded.album_id,
            file_name=excluded.file_name,
            local_path=excluded.local_path,
            remote_path=excluded.remote_path,
            mime_type=excluded.mime_type,
            media_type=excluded.media_type,
            file_size=excluded.file_size,
            date_taken=excluded.date_taken,
            modified_time=excluded.modified_time,
            width=excluded.width,
            height=excluded.height,
            duration=excluded.duration,
            thumbnail_path=excluded.thumbnail_path,
            sync_status=excluded.sync_status,
            etag=excluded.etag,
            last_modified=excluded.last_modified
    )"));
    q.bindValue(QStringLiteral(":id"), m.id);
    q.bindValue(QStringLiteral(":album_id"), m.albumId);
    q.bindValue(QStringLiteral(":file_name"), m.fileName);
    q.bindValue(QStringLiteral(":local_path"), m.localPath);
    q.bindValue(QStringLiteral(":remote_path"), m.remotePath);
    q.bindValue(QStringLiteral(":mime_type"), m.mimeType);
    q.bindValue(QStringLiteral(":media_type"), m.mediaType);
    q.bindValue(QStringLiteral(":file_size"), m.fileSize);
    q.bindValue(QStringLiteral(":date_taken"), m.dateTaken.isValid() ? m.dateTaken.toString(Qt::ISODate) : QString());
    q.bindValue(QStringLiteral(":modified_time"), m.modifiedTime.isValid() ? m.modifiedTime.toString(Qt::ISODate) : QString());
    q.bindValue(QStringLiteral(":width"), m.width);
    q.bindValue(QStringLiteral(":height"), m.height);
    q.bindValue(QStringLiteral(":duration"), m.duration);
    q.bindValue(QStringLiteral(":thumbnail_path"), m.thumbnailPath);
    q.bindValue(QStringLiteral(":sync_status"), m.syncStatus);
    q.bindValue(QStringLiteral(":etag"), m.etag);
    q.bindValue(QStringLiteral(":last_modified"), m.lastModified);
    if (!q.exec()) {
        qWarning() << "upsert failed:" << q.lastError().text();
        return false;
    }
    return true;
}

bool MediaRepository::insertIfAbsent(const Media &m, bool *inserted)
{
    QSqlQuery q(db());
    q.prepare(QStringLiteral("SELECT 1 FROM Media WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), m.id);
    if (!q.exec())
        return false;
    if (q.next()) {
        if (inserted) *inserted = false;
        return true;
    }
    const bool ok = upsert(m);
    if (inserted) *inserted = ok;
    return ok;
}

bool MediaRepository::update(const Media &m)
{
    return upsert(m);
}

bool MediaRepository::remove(const QString &id)
{
    QSqlQuery q(db());
    q.prepare(QStringLiteral("DELETE FROM Media WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), id);
    if (!q.exec()) {
        qWarning() << "remove failed:" << q.lastError().text();
        return false;
    }
    return true;
}

bool MediaRepository::removeByAlbum(const QString &albumId)
{
    QSqlQuery q(db());
    q.prepare(QStringLiteral("DELETE FROM Media WHERE album_id = :album"));
    q.bindValue(QStringLiteral(":album"), albumId);
    return q.exec();
}

Media MediaRepository::byId(const QString &id)
{
    QSqlQuery q(db());
    q.prepare(QStringLiteral("SELECT * FROM Media WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), id);
    if (q.exec() && q.next())
        return fromQuery(q);
    return Media{};
}

QList<Media> MediaRepository::all()
{
    QList<Media> out;
    QSqlQuery q(db());
    if (!q.exec(QStringLiteral("SELECT * FROM Media ORDER BY date_taken DESC, file_name ASC"))) {
        qWarning() << "all failed:" << q.lastError().text();
        return out;
    }
    while (q.next())
        out.append(fromQuery(q));
    return out;
}

QList<Media> MediaRepository::byAlbum(const QString &albumId)
{
    QList<Media> out;
    QSqlQuery q(db());
    q.prepare(QStringLiteral("SELECT * FROM Media WHERE album_id = :album ORDER BY date_taken DESC, file_name ASC"));
    q.bindValue(QStringLiteral(":album"), albumId);
    if (q.exec()) {
        while (q.next())
            out.append(fromQuery(q));
    }
    return out;
}

QList<Media> MediaRepository::byStatus(const QString &status)
{
    QList<Media> out;
    QSqlQuery q(db());
    q.prepare(QStringLiteral("SELECT * FROM Media WHERE sync_status = :status"));
    q.bindValue(QStringLiteral(":status"), status);
    if (q.exec()) {
        while (q.next())
            out.append(fromQuery(q));
    }
    return out;
}

QList<Media> MediaRepository::search(const QString &text)
{
    QList<Media> out;
    QSqlQuery q(db());
    q.prepare(QStringLiteral("SELECT * FROM Media WHERE file_name LIKE :like ORDER BY date_taken DESC LIMIT 500"));
    q.bindValue(QStringLiteral(":like"), QStringLiteral("%%1%").arg(text));
    if (q.exec()) {
        while (q.next())
            out.append(fromQuery(q));
    }
    return out;
}

bool MediaRepository::setSyncStatus(const QString &id, const QString &status)
{
    QSqlQuery q(db());
    q.prepare(QStringLiteral("UPDATE Media SET sync_status = :status WHERE id = :id"));
    q.bindValue(QStringLiteral(":status"), status);
    q.bindValue(QStringLiteral(":id"), id);
    return q.exec();
}

bool MediaRepository::setSyncStatusByRemotePath(const QString &remotePath, const QString &status)
{
    QSqlQuery q(db());
    q.prepare(QStringLiteral("UPDATE Media SET sync_status = :status WHERE remote_path = :path"));
    q.bindValue(QStringLiteral(":status"), status);
    q.bindValue(QStringLiteral(":path"), remotePath);
    return q.exec();
}

bool MediaRepository::setThumbnailPath(const QString &id, const QString &path)
{
    QSqlQuery q(db());
    q.prepare(QStringLiteral("UPDATE Media SET thumbnail_path = :path WHERE id = :id"));
    q.bindValue(QStringLiteral(":path"), path);
    q.bindValue(QStringLiteral(":id"), id);
    return q.exec();
}

bool MediaRepository::setDateTaken(const QString &id, const QDateTime &dt)
{
    QSqlQuery q(db());
    q.prepare(QStringLiteral("UPDATE Media SET date_taken = :dt WHERE id = :id"));
    q.bindValue(QStringLiteral(":dt"), dt.isValid() ? dt.toString(Qt::ISODate) : QString());
    q.bindValue(QStringLiteral(":id"), id);
    return q.exec();
}

bool MediaRepository::setAlbum(const QString &id, const QString &albumId)
{
    QSqlQuery q(db());
    q.prepare(QStringLiteral("UPDATE Media SET album_id = :album WHERE id = :id"));
    q.bindValue(QStringLiteral(":album"), albumId);
    q.bindValue(QStringLiteral(":id"), id);
    return q.exec();
}

bool MediaRepository::updatePaths(const QString &id, const QString &localPath, const QString &remotePath)
{
    QSqlQuery q(db());
    q.prepare(QStringLiteral("UPDATE Media SET local_path = :lp, remote_path = :rp WHERE id = :id"));
    q.bindValue(QStringLiteral(":lp"), localPath);
    q.bindValue(QStringLiteral(":rp"), remotePath);
    q.bindValue(QStringLiteral(":id"), id);
    return q.exec();
}

bool MediaRepository::setDimensions(const QString &id, int width, int height, int duration)
{
    QSqlQuery q(db());
    q.prepare(QStringLiteral("UPDATE Media SET width = :w, height = :h, duration = :d WHERE id = :id"));
    q.bindValue(QStringLiteral(":w"), width);
    q.bindValue(QStringLiteral(":h"), height);
    q.bindValue(QStringLiteral(":d"), duration);
    q.bindValue(QStringLiteral(":id"), id);
    return q.exec();
}

bool MediaRepository::setFileSize(const QString &id, qint64 size)
{
    QSqlQuery q(db());
    q.prepare(QStringLiteral("UPDATE Media SET file_size = :size WHERE id = :id"));
    q.bindValue(QStringLiteral(":size"), size);
    q.bindValue(QStringLiteral(":id"), id);
    return q.exec();
}

int MediaRepository::countByAlbum(const QString &albumId)
{
    QSqlQuery q(db());
    q.prepare(QStringLiteral("SELECT COUNT(*) FROM Media WHERE album_id = :album"));
    q.bindValue(QStringLiteral(":album"), albumId);
    if (q.exec() && q.next())
        return q.value(0).toInt();
    return 0;
}

QStringList MediaRepository::idsByAlbum(const QString &albumId)
{
    QStringList out;
    QSqlQuery q(db());
    q.prepare(QStringLiteral("SELECT id FROM Media WHERE album_id = :album ORDER BY date_taken DESC, file_name ASC"));
    q.bindValue(QStringLiteral(":album"), albumId);
    if (q.exec()) {
        while (q.next())
            out.append(q.value(0).toString());
    }
    return out;
}

QVariantMap MediaRepository::toVariant(const Media &m)
{
    QVariantMap map;
    map[QStringLiteral("id")] = m.id;
    map[QStringLiteral("albumId")] = m.albumId;
    map[QStringLiteral("fileName")] = m.fileName;
    map[QStringLiteral("localPath")] = m.localPath;
    map[QStringLiteral("remotePath")] = m.remotePath;
    map[QStringLiteral("mimeType")] = m.mimeType;
    map[QStringLiteral("mediaType")] = m.mediaType;
    map[QStringLiteral("isVideo")] = m.isVideo();
    map[QStringLiteral("fileSize")] = m.fileSize;
    map[QStringLiteral("sizeLabel")] = MediaUtils::formatBytes(m.fileSize);
    map[QStringLiteral("dateTaken")] = m.dateTaken.isValid() ? m.dateTaken.toString(Qt::ISODate) : QString();
    map[QStringLiteral("dateLabel")] = MediaUtils::friendlyDate(m.dateTaken);
    map[QStringLiteral("modifiedTime")] = m.modifiedTime.isValid() ? m.modifiedTime.toString(Qt::ISODate) : QString();
    map[QStringLiteral("width")] = m.width;
    map[QStringLiteral("height")] = m.height;
    map[QStringLiteral("duration")] = m.duration;
    map[QStringLiteral("durationLabel")] = MediaUtils::formatDuration(m.duration);
    map[QStringLiteral("thumbnailPath")] = m.thumbnailPath;
    map[QStringLiteral("syncStatus")] = m.syncStatus;
    map[QStringLiteral("etag")] = m.etag;
    map[QStringLiteral("lastModified")] = m.lastModified;
    return map;
}
