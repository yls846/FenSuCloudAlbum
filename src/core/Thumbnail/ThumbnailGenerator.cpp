#include "Thumbnail/ThumbnailGenerator.h"

#include <QImageReader>
#include <QImage>
#include <QDir>
#include <QFileInfo>
#include <QtConcurrent/QtConcurrentRun>
#include <QDebug>

namespace {
// 生成图片缩略图：QImageReader 设置目标尺寸，逐行解码，不整体读入
bool generateImage(const QString &src, const QString &dst, int maxDim)
{
    QImageReader reader(src);
    reader.setAutoTransform(true);
    const QSize orig = reader.size();
    if (!orig.isValid())
        return false;
    QSize scaled = orig;
    scaled.scale(maxDim, maxDim, Qt::KeepAspectRatio);
    reader.setScaledSize(scaled);
    const QImage img = reader.read();
    if (img.isNull())
        return false;
    QDir().mkpath(QFileInfo(dst).absolutePath());
    return img.save(dst, "JPG", 85);
}
}

ThumbnailGenerator::ThumbnailGenerator(QObject *parent)
    : QObject(parent)
{
    m_pool.setMaxThreadCount(2);   // 限制并发，避免内存暴涨
}

ThumbnailGenerator::~ThumbnailGenerator()
{
    m_pool.waitForDone();
}

void ThumbnailGenerator::setCacheDir(const QString &dir)
{
    m_cacheDir = dir;
    QDir().mkpath(dir);
}

QString ThumbnailGenerator::thumbPath(const QString &mediaId) const
{
    return m_cacheDir + QStringLiteral("/") + mediaId + QStringLiteral("_t.jpg");
}

QString ThumbnailGenerator::previewPath(const QString &mediaId) const
{
    return m_cacheDir + QStringLiteral("/") + mediaId + QStringLiteral("_p.jpg");
}

QString ThumbnailGenerator::cachedThumbnail(const QString &mediaId) const
{
    const QString p = thumbPath(mediaId);
    return QFileInfo::exists(p) ? p : QString();
}

QString ThumbnailGenerator::cachedPreview(const QString &mediaId) const
{
    const QString p = previewPath(mediaId);
    return QFileInfo::exists(p) ? p : QString();
}

void ThumbnailGenerator::request(const QString &mediaId, const QString &sourcePath, bool isVideo)
{
    Q_UNUSED(isVideo)   // 视频缩略图 D 版使用首帧/占位，后续阶段接入视频提取
    {
        QMutexLocker lock(&m_mutex);
        if (m_inFlight.contains(mediaId))
            return;
        const QString cached = cachedThumbnail(mediaId);
        if (!cached.isEmpty()) {
            emit thumbnailReady(mediaId, cached);
            return;
        }
        m_inFlight.insert(mediaId);
    }
    QtConcurrent::run(&m_pool, [this, mediaId, sourcePath]() {
        const QString dst = thumbPath(mediaId);
        const bool ok = generateImage(sourcePath, dst, 512);
        {
            QMutexLocker lock(&m_mutex);
            m_inFlight.remove(mediaId);
        }
        emit thumbnailReady(mediaId, ok ? dst : QString());
    });
}

void ThumbnailGenerator::requestPreview(const QString &mediaId, const QString &sourcePath)
{
    {
        QMutexLocker lock(&m_mutex);
        const QString cached = cachedPreview(mediaId);
        if (!cached.isEmpty()) {
            emit previewReady(mediaId, cached);
            return;
        }
    }
    QtConcurrent::run(&m_pool, [this, mediaId, sourcePath]() {
        const QString dst = previewPath(mediaId);
        const bool ok = generateImage(sourcePath, dst, 2048);
        emit previewReady(mediaId, ok ? dst : QString());
    });
}
