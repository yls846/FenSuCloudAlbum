#pragma once

#include <QObject>
#include <QString>
#include <QSet>
#include <QMutex>
#include <QThreadPool>

// 后台异步缩略图生成。
// 特性：并发受限、去重、缓存索引、损坏可重建。
// 超大图片使用 QImageReader 降采样解码，绝不整体读入内存。
class ThumbnailGenerator : public QObject
{
    Q_OBJECT
public:
    explicit ThumbnailGenerator(QObject *parent = nullptr);
    ~ThumbnailGenerator() override;

    void setCacheDir(const QString &dir);
    // 请求生成缩略图（sourceKey 用 media id；若已有有效缓存则直接回调）
    Q_INVOKABLE void request(const QString &mediaId, const QString &sourcePath, bool isVideo);
    // 请求生成预览图（查看器用，尺寸更大）
    Q_INVOKABLE void requestPreview(const QString &mediaId, const QString &sourcePath);

    Q_INVOKABLE QString cachedThumbnail(const QString &mediaId) const;
    Q_INVOKABLE QString cachedPreview(const QString &mediaId) const;

signals:
    void thumbnailReady(const QString &mediaId, const QString &filePath);
    void previewReady(const QString &mediaId, const QString &filePath);

private:
    void generate(const QString &mediaId, const QString &sourcePath, bool isVideo, bool preview);
    QString thumbPath(const QString &mediaId) const;
    QString previewPath(const QString &mediaId) const;

    QString m_cacheDir;
    QSet<QString> m_inFlight;      // 去重：同一 media 只生成一次
    QMutex m_mutex;
    QThreadPool m_pool;
};
