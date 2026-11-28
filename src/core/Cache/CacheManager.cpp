#include "Cache/CacheManager.h"

#include <QDir>
#include <QFileInfo>

CacheManager::CacheManager(QObject *parent)
    : QObject(parent)
{
}

void CacheManager::setRootDir(const QString &dir)
{
    m_root = dir;
    QDir().mkpath(dir);
    QDir().mkpath(dir + QStringLiteral("/thumbnails"));
    QDir().mkpath(dir + QStringLiteral("/previews"));
    QDir().mkpath(dir + QStringLiteral("/temp"));
    QDir().mkpath(dir + QStringLiteral("/video"));
}

qint64 CacheManager::dirSize(const QString &dir) const
{
    qint64 total = 0;
    const QFileInfoList list = QDir(dir).entryInfoList(QDir::Files | QDir::NoDotAndDotDot);
    for (const QFileInfo &fi : list)
        total += fi.size();
    return total;
}

void CacheManager::removeDirContents(const QString &dir)
{
    const QFileInfoList list = QDir(dir).entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &fi : list) {
        if (fi.isDir())
            removeDirContents(fi.absoluteFilePath());
        QFile::remove(fi.absoluteFilePath());
        QDir().rmdir(fi.absoluteFilePath());
    }
}

qint64 CacheManager::totalSize()
{
    if (m_root.isEmpty())
        return 0;
    return dirSize(m_root + QStringLiteral("/thumbnails"))
        + dirSize(m_root + QStringLiteral("/previews"))
        + dirSize(m_root + QStringLiteral("/temp"))
        + dirSize(m_root + QStringLiteral("/video"));
}

qint64 CacheManager::thumbnailsSize()
{
    return m_root.isEmpty() ? 0 : dirSize(m_root + QStringLiteral("/thumbnails"));
}

void CacheManager::clearThumbnails()
{
    if (m_root.isEmpty())
        return;
    removeDirContents(m_root + QStringLiteral("/thumbnails"));
    QDir().mkpath(m_root + QStringLiteral("/thumbnails"));
    emit cleared(QStringLiteral("thumbnails"));
}

void CacheManager::clearTemp()
{
    if (m_root.isEmpty())
        return;
    removeDirContents(m_root + QStringLiteral("/temp"));
    QDir().mkpath(m_root + QStringLiteral("/temp"));
    emit cleared(QStringLiteral("temp"));
}

void CacheManager::clearAll()
{
    if (m_root.isEmpty())
        return;
    clearThumbnails();
    clearTemp();
    removeDirContents(m_root + QStringLiteral("/previews"));
    QDir().mkpath(m_root + QStringLiteral("/previews"));
    removeDirContents(m_root + QStringLiteral("/video"));
    QDir().mkpath(m_root + QStringLiteral("/video"));
    emit cleared(QStringLiteral("all"));
}
