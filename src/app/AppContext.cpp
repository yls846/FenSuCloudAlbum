#include "AppContext.h"

#include "WebDAV/WebDAVClient.h"
#include "Sync/SyncManager.h"
#include "Thumbnail/ThumbnailGenerator.h"
#include "Cache/CacheManager.h"
#include "Editor/PhotoEditor.h"
#include "Database/DatabaseManager.h"
#include "Database/MediaRepository.h"
#include "Database/AlbumRepository.h"
#include "Media/Media.h"
#include "IPlatformService.h"

#include <QStandardPaths>
#include <QDir>
#include <QFileInfo>
#include <QUrl>
#include <QVariantMap>
#include <QImage>
#include <QBuffer>
#include <QSqlQuery>
#include <QDateTime>
#include <QDebug>
#include <QUuid>
#include <QDateTime>

AppContext::AppContext(QObject *parent)
    : QObject(parent)
{
    m_client = new WebDAVClient(this);
    m_sync = new SyncManager(this);
    m_sync->setWebDAVClient(m_client);
    m_thumbnails = new ThumbnailGenerator(this);
    m_cache = new CacheManager(this);
    m_editor = new PhotoEditor(this);

    connect(m_client, &WebDAVClient::connected, this,
            [this](bool ok, const QString &msg) {
        m_serverConnected = ok;
        emit serverConnectedChanged();
        emit connectionTested(ok, msg);
        if (ok)
            emit toast(msg);
    });
    connect(m_client, &WebDAVClient::entriesListed, this,
            [this](const QString &path, const QVariantList &entries, bool ok, const QString &msg) {
        Q_UNUSED(path) Q_UNUSED(entries) Q_UNUSED(ok)
        if (!msg.isEmpty())
            emit toast(msg);
    });
    connect(m_sync, &SyncManager::tasksChanged, this, [this]() {
        emit syncTasksChanged();
        updateSyncStatusText();
    });
    connect(m_sync, &SyncManager::albumProgress, this, [this](const QString &album, int done, int total) {
        m_syncStatusText = tr("正在同步：%1  %2 / %3").arg(album).arg(done).arg(total);
        emit syncStatusTextChanged();
    });
    connect(m_sync, &SyncManager::statusMessage, this, [this](const QString &msg) {
        m_syncStatusText = msg;
        emit syncStatusTextChanged();
    });
    connect(m_sync, &SyncManager::transferComplete, this, [this](const QString &op,
            const QString &remotePath, bool ok) {
        if (ok) {
            // 更新媒体状态后刷新
            if (op == QLatin1String("download"))
                emit toast(tr("下载完成：%1").arg(QFileInfo(remotePath).fileName()));
            else if (op == QLatin1String("upload"))
                emit toast(tr("上传完成：%1").arg(QFileInfo(remotePath).fileName()));
        }
        refreshPhotos();
    });
    connect(m_thumbnails, &ThumbnailGenerator::thumbnailReady, this,
            [this](const QString &id, const QString &path) {
        MediaRepository::setThumbnailPath(id, path);
        // 更新 QML 缓存并触发界面刷新
        const QString url = path.isEmpty() ? QString() : QStringLiteral("file://") + path;
        if (m_thumbCache.value(id) != url) {
            m_thumbCache.insert(id, url);
            ++m_thumbRevision;
            emit thumbRevisionChanged();
        }
        emit thumbnailReady(id, path);
    });
    connect(m_editor, &PhotoEditor::previewChanged, this, [this]() {
        emit editorPreviewChanged();
    });
    connect(m_editor, &PhotoEditor::errorOccurred, this, [this](const QString &m) {
        emit editorError(m);
    });
}

AppContext::~AppContext() = default;

void AppContext::setPlatformService(PlatformService *service)
{
    m_platform = service;
}

void AppContext::initialize()
{
    m_dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(m_dataDir);
    QDir().mkpath(m_dataDir + QStringLiteral("/Photos"));
    QDir().mkpath(m_dataDir + QStringLiteral("/Cache"));
    QDir().mkpath(m_dataDir + QStringLiteral("/Cache/thumbnails"));
    QDir().mkpath(m_dataDir + QStringLiteral("/Cache/previews"));
    QDir().mkpath(m_dataDir + QStringLiteral("/Cache/temp"));
    QDir().mkpath(m_dataDir + QStringLiteral("/Cache/video"));
    QDir().mkpath(m_dataDir + QStringLiteral("/Database"));

    if (!DatabaseManager::instance().initialize(m_dataDir + QStringLiteral("/Database/album.db"))) {
        qWarning() << "DB init failed";
    }

    m_cache->setRootDir(m_dataDir + QStringLiteral("/Cache"));
    m_thumbnails->setCacheDir(m_dataDir + QStringLiteral("/Cache/thumbnails"));

    loadConfigFromSecret();
    m_sync->initialize();
    refreshAlbums();
    refreshPhotos();
}

void AppContext::loadConfigFromSecret()
{
    if (!m_platform)
        return;
    const QByteArray url = m_platform->loadSecret(QStringLiteral("webdav_url"));
    const QByteArray user = m_platform->loadSecret(QStringLiteral("webdav_user"));
    const QByteArray pass = m_platform->loadSecret(QStringLiteral("webdav_pass"));
    if (!url.isEmpty()) {
        m_client->setCredentials(QUrl(QString::fromUtf8(url)),
                                 QString::fromUtf8(user),
                                 QString::fromUtf8(pass), true);
        m_hasConfig = true;
        emit configChanged();
    }
}

// ==================== 连接 ====================

void AppContext::testConnection(const QString &url, const QString &user,
                                const QString &password, bool allowInsecure)
{
    m_client->setCredentials(QUrl(url), user, password, allowInsecure);
    m_client->testConnection();
}

void AppContext::saveConnection(const QString &url, const QString &user,
                                const QString &password, bool allowInsecure)
{
    if (!m_platform)
        return;
    m_platform->saveSecret(QStringLiteral("webdav_url"), url.toUtf8());
    m_platform->saveSecret(QStringLiteral("webdav_user"), user.toUtf8());
    m_platform->saveSecret(QStringLiteral("webdav_pass"), password.toUtf8());
    m_client->setCredentials(QUrl(url), user, password, allowInsecure);
    m_hasConfig = true;
    emit configChanged();
    m_client->testConnection();
}

void AppContext::disconnectServer()
{
    if (m_platform) {
        m_platform->deleteSecret(QStringLiteral("webdav_url"));
        m_platform->deleteSecret(QStringLiteral("webdav_user"));
        m_platform->deleteSecret(QStringLiteral("webdav_pass"));
    }
    m_hasConfig = false;
    m_serverConnected = false;
    emit configChanged();
    emit serverConnectedChanged();
}

// ==================== 相册 ====================

void AppContext::refreshAlbums()
{
    // 相册 = 数据库 Albums 表 + 本地目录扫描
    const QList<Album> albums = AlbumRepository::all();
    QVariantList list;
    for (const Album &a : albums)
        list.append(AlbumRepository::toVariant(a));

    // 本地 Photos 目录扫描，未入库的文件夹补录
    const QDir photosDir(m_dataDir + QStringLiteral("/Photos"));
    const QFileInfoList dirs = photosDir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &d : dirs) {
        Album a = AlbumRepository::byName(d.fileName());
        if (a.id.isEmpty()) {
            a.id = QUuid::createUuid().toString();
            a.name = d.fileName();
            a.remotePath = QStringLiteral("Photos/") + d.fileName();
            a.localPath = d.absoluteFilePath();
            AlbumRepository::upsert(a);
            list.append(AlbumRepository::toVariant(a));
        }
    }

    // 统计每张相册媒体数
    for (QVariant &v : list) {
        QVariantMap m = v.toMap();
        const int count = MediaRepository::countByAlbum(m.value(QStringLiteral("id")).toString());
        m[QStringLiteral("mediaCount")] = count;
        m[QStringLiteral("countLabel")] = tr("%1 项内容").arg(count);
        // 封面
        QString cover;
        if (!m.value(QStringLiteral("coverMediaId")).toString().isEmpty()) {
            const Media cm = MediaRepository::byId(m.value(QStringLiteral("coverMediaId")).toString());
            cover = cm.thumbnailPath;
        }
        if (cover.isEmpty()) {
            const QList<Media> ms = MediaRepository::byAlbum(m.value(QStringLiteral("id")).toString());
            if (!ms.isEmpty())
                cover = ms.first().thumbnailPath;
        }
        m[QStringLiteral("coverPath")] = cover;
        v = m;
    }

    // 网络刷新（异步）
    if (m_hasConfig) {
        m_client->propfind(QStringLiteral("Photos"), 1);
    }
    Q_UNUSED(m_hasConfig)

    if (list != m_albumsCache) {
        m_albumsCache = list;
        emit albumsChanged();
    }
}

void AppContext::openAlbum(const QString &albumId)
{
    m_currentAlbumId = albumId;
    m_albumDetailOpen = true;
    emit currentAlbumChanged();
    emit albumDetailChanged();
}

void AppContext::closeAlbumDetail()
{
    m_albumDetailOpen = false;
    m_currentAlbumId.clear();
    emit albumDetailChanged();
    emit currentAlbumChanged();
}

void AppContext::refreshAlbumDetail()
{
    emit currentAlbumChanged();
}

void AppContext::openViewer(const QVariantList &items, int index)
{
    if (items.isEmpty())
        return;
    m_viewerItems = items;
    m_viewerIndex = qBound(0, index, items.size() - 1);
    m_viewerOpen = true;
    emit viewerChanged();
}

void AppContext::closeViewer()
{
    m_viewerOpen = false;
    emit viewerChanged();
}

void AppContext::viewerNext()
{
    if (m_viewerIndex < m_viewerItems.size() - 1) {
        ++m_viewerIndex;
        emit viewerChanged();
    }
}

void AppContext::viewerPrevious()
{
    if (m_viewerIndex > 0) {
        --m_viewerIndex;
        emit viewerChanged();
    }
}

void AppContext::openEditor(const QString &sourcePath)
{
    if (m_editor->open(sourcePath, 2048)) {
        m_editingSource = sourcePath;
        m_editorOpen = true;
        emit editorChanged();
    }
}

void AppContext::closeEditor()
{
    m_editorOpen = false;
    emit editorChanged();
}

void AppContext::openSettings()
{
    m_settingsOpen = true;
    emit settingsChanged();
}

void AppContext::closeSettings()
{
    m_settingsOpen = false;
    emit settingsChanged();
}

void AppContext::refreshPhotos()
{
    buildPhotoGroups();
    emit photosChanged();
}

void AppContext::buildPhotoGroups()
{
    // 按日期分组（今天/昨天/具体日期）
    const QList<Media> all = MediaRepository::all();
    QVariantList groups;
    QString currentKey;
    QVariantList currentItems;
    for (const Media &m : all) {
        const QString key = m.dateTaken.isValid() ? m.dateTaken.date().toString(Qt::ISODate)
                                                  : QStringLiteral("unknown");
        if (key != currentKey && !currentItems.isEmpty()) {
            QVariantMap g;
            g[QStringLiteral("title")] = MediaUtils::friendlyDate(
                MediaRepository::byId(currentItems.first().toMap().value(QStringLiteral("id")).toString()).dateTaken);
            g[QStringLiteral("items")] = currentItems;
            groups.append(g);
            currentItems.clear();
        }
        currentKey = key;
        currentItems.append(MediaRepository::toVariant(m));
    }
    if (!currentItems.isEmpty()) {
        QVariantMap g;
        QVariantMap first = currentItems.first().toMap();
        const QDateTime dt = QDateTime::fromString(first.value(QStringLiteral("dateTaken")).toString(), Qt::ISODate);
        g[QStringLiteral("title")] = MediaUtils::friendlyDate(dt);
        g[QStringLiteral("items")] = currentItems;
        groups.append(g);
    }
    m_photoGroups = groups;
}

QVariantList AppContext::currentAlbumMedia() const
{
    QVariantList list;
    if (m_currentAlbumId.isEmpty())
        return list;
    const QList<Media> ms = MediaRepository::byAlbum(m_currentAlbumId);
    for (const Media &m : ms)
        list.append(MediaRepository::toVariant(m));
    return list;
}

void AppContext::createAlbum(const QString &name)
{
    const QString clean = name.trimmed();
    if (clean.isEmpty()) {
        emit toast(tr("相册名不能为空"));
        return;
    }
    // 本地目录
    const QString localDir = m_dataDir + QStringLiteral("/Photos/") + clean;
    if (QDir().mkpath(localDir)) {
        Album a;
        a.id = QUuid::createUuid().toString();
        a.name = clean;
        a.remotePath = QStringLiteral("Photos/") + clean;
        a.localPath = localDir;
        AlbumRepository::upsert(a);
        if (m_hasConfig)
            m_client->mkcol(a.remotePath);
        refreshAlbums();
        emit toast(tr("已创建相册：%1").arg(clean));
    } else {
        emit toast(tr("创建相册失败"));
    }
}

void AppContext::renameAlbum(const QString &albumId, const QString &newName)
{
    const Album a = AlbumRepository::byId(albumId);
    if (a.id.isEmpty())
        return;
    const QString newRemote = QStringLiteral("Photos/") + newName;
    const QString newLocal = m_dataDir + QStringLiteral("/Photos/") + newName;
    // 远端 MOVE + 本地 rename + DB 更新
    if (m_hasConfig)
        m_client->move(a.remotePath, newRemote);
    QDir().rename(a.localPath, newLocal);
    AlbumRepository::rename(albumId, newName, newRemote, newLocal);
    // 更新该相册下所有媒体的路径
    const QList<Media> ms = MediaRepository::byAlbum(albumId);
    for (const Media &m : ms) {
        const QString newRemoteFile = newRemote + QLatin1Char('/') + m.fileName;
        const QString newLocalFile = newLocal + QLatin1Char('/') + m.fileName;
        MediaRepository::updatePaths(m.id, newLocalFile, newRemoteFile);
    }
    refreshAlbums();
    emit toast(tr("已重命名"));
}

void AppContext::deleteAlbum(const QString &albumId)
{
    const Album a = AlbumRepository::byId(albumId);
    if (a.id.isEmpty())
        return;
    if (m_hasConfig)
        m_client->remove(a.remotePath);
    // 本地：不直接删除原图，先移到 temp 待清理（删除保护）
    QDir().rename(a.localPath, m_dataDir + QStringLiteral("/Cache/temp/deleted_") + a.name);
    AlbumRepository::remove(albumId);
    MediaRepository::removeByAlbum(albumId);
    refreshAlbums();
    refreshPhotos();
    emit toast(tr("相册已删除"));
}

void AppContext::setAlbumCover(const QString &albumId, const QString &mediaId)
{
    AlbumRepository::setCover(albumId, mediaId);
    refreshAlbums();
}

// ==================== 同步 ====================

void AppContext::syncAlbumById(const QString &albumId)
{
    const Album a = AlbumRepository::byId(albumId);
    if (a.id.isEmpty() || !m_hasConfig) {
        emit toast(tr("请先配置 WebDAV 服务器"));
        return;
    }
    m_sync->syncAlbum(a.id, a.name, a.localPath, a.remotePath);
}

void AppContext::downloadAlbumById(const QString &albumId)
{
    const Album a = AlbumRepository::byId(albumId);
    if (a.id.isEmpty() || !m_hasConfig) {
        emit toast(tr("请先配置 WebDAV 服务器"));
        return;
    }
    m_sync->downloadAlbum(a.id, a.name, a.localPath, a.remotePath);
}

void AppContext::syncAll()
{
    const QList<Album> albums = AlbumRepository::all();
    for (const Album &a : albums)
        syncAlbumById(a.id);
}

void AppContext::pauseSync() { m_sync->pause(); }
void AppContext::resumeSync() { m_sync->resume(); }
void AppContext::cancelSync() { m_sync->cancelAll(); }
void AppContext::retryFailed() { m_sync->retryFailed(); }

void AppContext::updateSyncStatusText()
{
    m_syncStatusText = tr("等待中：%1 已完成：%2 失败：%3")
        .arg(m_sync->pendingCount()).arg(m_sync->runningCount()).arg(m_sync->failedCount());
    emit syncStatusTextChanged();
}

// ==================== 搜索 ====================

void AppContext::search(const QString &text)
{
    m_searchResults.clear();
    if (text.trimmed().isEmpty()) {
        emit searchChanged();
        return;
    }
    const QList<Media> ms = MediaRepository::search(text.trimmed());
    for (const Media &m : ms)
        m_searchResults.append(MediaRepository::toVariant(m));
    emit searchChanged();
}

QString AppContext::thumbnailFor(const QString &mediaId)
{
    const QString cached = m_thumbnails->cachedThumbnail(mediaId);
    if (!cached.isEmpty())
        return cached;
    const Media m = MediaRepository::byId(mediaId);
    if (!m.thumbnailPath.isEmpty())
        return m.thumbnailPath;
    return QString();
}

void AppContext::requestThumbnail(const QString &mediaId, const QString &sourcePath, bool isVideo)
{
    m_thumbnails->request(mediaId, sourcePath, isVideo);
}

QString AppContext::thumbUrl(const QString &mediaId)
{
    // 通过 getter 读取修订计数，让 QML 绑定系统建立依赖，缓存更新后自动重算
    const int rev = thumbRevision();
    Q_UNUSED(rev)
    return m_thumbCache.value(mediaId);
}

void AppContext::ensureThumbnail(const QString &mediaId, const QString &sourcePath, bool isVideo)
{
    if (m_thumbCache.contains(mediaId) || sourcePath.isEmpty())
        return;
    // 占位防止重复请求
    m_thumbCache.insert(mediaId, QString());
    ++m_thumbRevision;
    emit thumbRevisionChanged();
    requestThumbnail(mediaId, sourcePath, isVideo);
}

// ==================== 媒体操作 ====================

void AppContext::deleteMedia(const QVariantList &mediaIds, bool fromDevice, bool fromCloud)
{
    for (const QVariant &v : mediaIds) {
        const QString id = v.toString();
        const Media m = MediaRepository::byId(id);
        if (m.id.isEmpty())
            continue;
        if (fromCloud && m_hasConfig && !m.remotePath.isEmpty())
            m_sync->deleteRemote(m.remotePath);
        if (fromDevice && !m.localPath.isEmpty())
            QFile::remove(m.localPath);
        // 双删才彻底删行；否则保留记录并标记
        if (fromDevice && fromCloud)
            MediaRepository::remove(id);
        else if (fromCloud)
            MediaRepository::setSyncStatus(id, QStringLiteral("REMOTE_DELETED"));
        else if (fromDevice)
            MediaRepository::setSyncStatus(id, QStringLiteral("LOCAL_ONLY"));
    }
    refreshPhotos();
    refreshAlbums();
    emit toast(tr("已删除 %1 项").arg(mediaIds.size()));
}

void AppContext::moveMediaToAlbum(const QVariantList &mediaIds, const QString &albumId)
{
    const Album a = AlbumRepository::byId(albumId);
    if (a.id.isEmpty())
        return;
    for (const QVariant &v : mediaIds) {
        const Media m = MediaRepository::byId(v.toString());
        if (m.id.isEmpty())
            continue;
        const QString newLocal = a.localPath + QLatin1Char('/') + m.fileName;
        const QString newRemote = a.remotePath + QLatin1Char('/') + m.fileName;
        if (!m.localPath.isEmpty())
            QFile::rename(m.localPath, newLocal);
        if (m_hasConfig && !m.remotePath.isEmpty())
            m_sync->moveRemote(m.remotePath, newRemote);
        MediaRepository::setAlbum(m.id, albumId);
        MediaRepository::updatePaths(m.id, newLocal, newRemote);
    }
    refreshPhotos();
    refreshAlbums();
    emit toast(tr("已移动 %1 项").arg(mediaIds.size()));
}

void AppContext::setMediaDate(const QVariantList &mediaIds, const QString &isoDateTime)
{
    const QDateTime dt = QDateTime::fromString(isoDateTime, Qt::ISODate);
    if (!dt.isValid()) {
        emit toast(tr("日期格式无效"));
        return;
    }
    for (const QVariant &v : mediaIds)
        MediaRepository::setDateTaken(v.toString(), dt);
    refreshPhotos();
    refreshAlbums();
    emit toast(tr("已修改日期和时间"));
}

void AppContext::downloadOriginal(const QString &mediaId)
{
    const Media m = MediaRepository::byId(mediaId);
    if (m.id.isEmpty() || !m_hasConfig) {
        emit toast(tr("无法下载：请检查连接配置"));
        return;
    }
    const QString dest = m.localPath.isEmpty()
        ? m_dataDir + QStringLiteral("/Photos/下载/") + m.fileName
        : m.localPath;
    QDir().mkpath(QFileInfo(dest).absolutePath());
    m_sync->downloadFile(m.remotePath, dest, m.albumId, m.albumId);
}

QString AppContext::mediaInfo(const QString &mediaId)
{
    const Media m = MediaRepository::byId(mediaId);
    if (m.id.isEmpty())
        return QString();
    return tr("文件名：%1\n大小：%2\n尺寸：%3×%4\n拍摄时间：%5\n修改时间：%6\n同步状态：%7")
        .arg(m.fileName, MediaUtils::formatBytes(m.fileSize),
             QString::number(m.width), QString::number(m.height),
             MediaUtils::friendlyDateTime(m.dateTaken),
             MediaUtils::friendlyDateTime(m.modifiedTime), m.syncStatus);
}

// ==================== 编辑 ====================

bool AppContext::editImage(const QString &sourcePath)
{
    return m_editor->open(sourcePath, 2048);
}

bool AppContext::saveEditedCopy(const QString &destPath)
{
    return m_editor->saveCopy(destPath);
}

void AppContext::applyEdit(const QVariantMap &params) { m_editor->adjust(params); }
void AppContext::autoEnhanceImage() { m_editor->autoEnhance(); }
void AppContext::cropImage(int x, int y, int w, int h) { m_editor->crop(QRect(x, y, w, h)); }
void AppContext::rotateImage(int degrees) { m_editor->rotate(degrees); }
void AppContext::flipImage(bool horizontal) { m_editor->flip(horizontal); }
void AppContext::applyImageFilter(const QString &name, double strength) { m_editor->applyFilter(name, strength); }
void AppContext::undoEdit() { m_editor->undo(); }

QVariant AppContext::editedPreview()
{
    const QImage img = m_editor->preview();
    if (img.isNull())
        return QVariant();
    // 转为 PNG 数据经 data URL 返回 QML
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    img.save(&buffer, "JPG", 90);
    return QString::fromLatin1("data:image/jpeg;base64,") + QString::fromLatin1(bytes.toBase64());
}

// ==================== 缓存 ====================

qint64 AppContext::cacheSize() { return m_cache->totalSize(); }
void AppContext::clearCache() { m_cache->clearAll(); }

// ==================== 工具 ====================

QString AppContext::formatBytes(qint64 bytes) const { return MediaUtils::formatBytes(bytes); }
QString AppContext::formatDuration(int seconds) const { return MediaUtils::formatDuration(seconds); }

void AppContext::shareLocalFile(const QString &path)
{
    if (m_platform)
        m_platform->shareFile(path);
}

QString AppContext::cameraDir() const { return m_platform ? m_platform->cameraDirectory() : QString(); }
QString AppContext::picturesDir() const { return m_platform ? m_platform->picturesDirectory() : QString(); }
QString AppContext::screenshotsDir() const { return m_platform ? m_platform->screenshotsDirectory() : QString(); }
QString AppContext::appDataDir() const { return m_dataDir; }

bool AppContext::isDarkTheme() const
{
    return setting(QStringLiteral("theme"), QStringLiteral("light")) == QStringLiteral("dark");
}

void AppContext::setDarkTheme(bool dark)
{
    setSetting(QStringLiteral("theme"), dark ? QStringLiteral("dark") : QStringLiteral("light"));
    emit darkThemeChanged();
}

QString AppContext::setting(const QString &key, const QString &def) const
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral("SELECT value FROM AppSettings WHERE key = :k"));
    q.bindValue(QStringLiteral(":k"), key);
    if (q.exec() && q.next())
        return q.value(0).toString();
    return def;
}

void AppContext::setSetting(const QString &key, const QString &value)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral(R"(
        INSERT INTO AppSettings (key, value) VALUES (:k, :v)
        ON CONFLICT(key) DO UPDATE SET value = excluded.value
    )"));
    q.bindValue(QStringLiteral(":k"), key);
    q.bindValue(QStringLiteral(":v"), value);
    q.exec();
}

// ==================== 属性访问 ====================

QVariantList AppContext::albums() const { return m_albumsCache; }
QVariantList AppContext::photoGroups() const { return m_photoGroups; }
QVariantList AppContext::searchResults() const { return m_searchResults; }
QVariantList AppContext::syncTasks() const { return m_sync->taskList(); }
