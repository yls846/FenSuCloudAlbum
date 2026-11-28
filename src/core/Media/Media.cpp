#include "Media/Media.h"

#include <QFileInfo>
#include <QMimeDatabase>
#include <QMimeType>

namespace MediaUtils {

QString mediaTypeFromMime(const QString &mime)
{
    if (mime.startsWith(QLatin1String("image/")))
        return QStringLiteral("photo");
    if (mime.startsWith(QLatin1String("video/")))
        return QStringLiteral("video");
    return QStringLiteral("unknown");
}

QString mimeFromFileName(const QString &fileName)
{
    static QMimeDatabase db;
    const QMimeType t = db.mimeTypeForFile(fileName);
    return t.name();
}

bool isSupportedImage(const QString &fileName)
{
    static const QStringList exts = {
        QStringLiteral("jpg"), QStringLiteral("jpeg"), QStringLiteral("png"),
        QStringLiteral("gif"), QStringLiteral("bmp"), QStringLiteral("webp"),
        QStringLiteral("heic"), QStringLiteral("heif"), QStringLiteral("tiff"),
        QStringLiteral("tif"), QStringLiteral("avif")
    };
    const QString ext = QFileInfo(fileName).suffix().toLower();
    return exts.contains(ext);
}

bool isSupportedVideo(const QString &fileName)
{
    static const QStringList exts = {
        QStringLiteral("mp4"), QStringLiteral("mkv"), QStringLiteral("webm"),
        QStringLiteral("mov"), QStringLiteral("avi"), QStringLiteral("m4v"),
        QStringLiteral("3gp"), QStringLiteral("ts"), QStringLiteral("flv")
    };
    const QString ext = QFileInfo(fileName).suffix().toLower();
    return exts.contains(ext);
}

QString formatBytes(qint64 bytes)
{
    if (bytes < 0)
        return QStringLiteral("-");
    const double kb = 1024.0;
    const double mb = kb * 1024.0;
    const double gb = mb * 1024.0;
    if (bytes >= gb)
        return QString::asprintf("%.2f GB", bytes / gb);
    if (bytes >= mb)
        return QString::asprintf("%.1f MB", bytes / mb);
    if (bytes >= kb)
        return QString::asprintf("%.1f KB", bytes / kb);
    return QString::asprintf("%lld B", static_cast<long long>(bytes));
}

QString formatDuration(int seconds)
{
    if (seconds <= 0)
        return QStringLiteral("0:00");
    const int h = seconds / 3600;
    const int m = (seconds % 3600) / 60;
    const int s = seconds % 60;
    if (h > 0)
        return QString::asprintf("%d:%02d:%02d", h, m, s);
    return QString::asprintf("%d:%02d", m, s);
}

QString friendlyDate(const QDateTime &dt)
{
    if (!dt.isValid())
        return QObject::tr("未知日期");
    const QDate today = QDate::currentDate();
    const QDate d = dt.date();
    if (d == today)
        return QObject::tr("今天");
    if (d == today.addDays(-1))
        return QObject::tr("昨天");
    const QString weekday = QLocale::system().dayName(d.dayOfWeek(), QLocale::LongFormat);
    return QStringLiteral("%1年%2月%3日 %4")
        .arg(d.year()).arg(d.month()).arg(d.day()).arg(weekday);
}

QString friendlyDateTime(const QDateTime &dt)
{
    if (!dt.isValid())
        return QObject::tr("未知");
    return friendlyDate(dt) + QLatin1Char(' ')
        + dt.time().toString(QStringLiteral("HH:mm"));
}

}
