#pragma once

#include <QString>
#include <QDateTime>
#include <QObject>
#include <QLocale>

namespace SyncStatus {
inline const QString LocalOnly = QStringLiteral("LOCAL_ONLY");
inline const QString RemoteOnly = QStringLiteral("REMOTE_ONLY");
inline const QString Synced = QStringLiteral("SYNCED");
inline const QString Downloading = QStringLiteral("DOWNLOADING");
inline const QString Uploading = QStringLiteral("UPLOADING");
inline const QString ModifiedLocal = QStringLiteral("MODIFIED_LOCAL");
inline const QString ModifiedRemote = QStringLiteral("MODIFIED_REMOTE");
inline const QString Conflict = QStringLiteral("CONFLICT");
inline const QString RemoteDeleted = QStringLiteral("REMOTE_DELETED");
inline const QString Error = QStringLiteral("ERROR");
}

// 媒体统一模型：照片与视频
struct Media {
    QString id;
    QString albumId;
    QString fileName;
    QString localPath;
    QString remotePath;
    QString mimeType;
    QString mediaType;              // "photo" | "video"
    qint64 fileSize = 0;
    QDateTime dateTaken;            // 展示用拍摄时间
    QDateTime modifiedTime;
    int width = 0;
    int height = 0;
    int duration = 0;               // 秒（视频）
    QString thumbnailPath;
    QString syncStatus = SyncStatus::LocalOnly;
    QString etag;
    QString lastModified;

    bool isVideo() const { return mediaType == QLatin1String("video"); }
};

namespace MediaUtils {

QString mediaTypeFromMime(const QString &mime);
QString mimeFromFileName(const QString &fileName);
bool isSupportedImage(const QString &fileName);
bool isSupportedVideo(const QString &fileName);

QString formatBytes(qint64 bytes);
QString formatDuration(int seconds);
// "今天" / "昨天" / "2026年9月19日 星期六"
QString friendlyDate(const QDateTime &dt);
QString friendlyDateTime(const QDateTime &dt);

}
