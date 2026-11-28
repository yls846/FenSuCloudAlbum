#pragma once

#include <QObject>
#include <QString>
#include <QUrl>
#include <QVariantList>
#include <QAbstractListModel>
#include <QHash>

class WebDAVClient;
class SyncManager;
class ThumbnailGenerator;
class CacheManager;
class PhotoEditor;
class DatabaseManager;
class PlatformService;

// QML 与 C++ 核心之间的桥接控制器（单例）。
class AppContext : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QVariantList albums READ albums NOTIFY albumsChanged)
    Q_PROPERTY(QVariantList photoGroups READ photoGroups NOTIFY photosChanged)
    Q_PROPERTY(QVariantList searchResults READ searchResults NOTIFY searchChanged)
    Q_PROPERTY(QVariantList syncTasks READ syncTasks NOTIFY syncTasksChanged)
    Q_PROPERTY(QString currentAlbumId READ currentAlbumId NOTIFY currentAlbumChanged)
    Q_PROPERTY(QVariantList currentAlbumMedia READ currentAlbumMedia NOTIFY currentAlbumChanged)
    Q_PROPERTY(QString syncStatusText READ syncStatusText NOTIFY syncStatusTextChanged)
    Q_PROPERTY(bool serverConnected READ serverConnected NOTIFY serverConnectedChanged)
    Q_PROPERTY(bool hasConfig READ hasConfig NOTIFY configChanged)
    // 查看器状态
    Q_PROPERTY(bool viewerOpen READ viewerOpen NOTIFY viewerChanged)
    Q_PROPERTY(QVariantList viewerItems READ viewerItems NOTIFY viewerChanged)
    Q_PROPERTY(int viewerIndex READ viewerIndex NOTIFY viewerChanged)
    // 编辑器状态
    Q_PROPERTY(bool editorOpen READ editorOpen NOTIFY editorChanged)
    Q_PROPERTY(QString editingSource READ editingSource NOTIFY editorChanged)
    // 设置页状态
    Q_PROPERTY(bool settingsOpen READ settingsOpen NOTIFY settingsChanged)
    // 相册详情状态
    Q_PROPERTY(bool albumDetailOpen READ albumDetailOpen NOTIFY albumDetailChanged)

public:
    explicit AppContext(QObject *parent = nullptr);
    ~AppContext() override;

    void setPlatformService(PlatformService *service);
    void initialize();

    // ---- 数据属性 ----
    QVariantList albums() const;
    QVariantList photoGroups() const;
    QVariantList searchResults() const;
    QVariantList syncTasks() const;
    QString currentAlbumId() const { return m_currentAlbumId; }
    QVariantList currentAlbumMedia() const;
    QString syncStatusText() const { return m_syncStatusText; }
    bool serverConnected() const { return m_serverConnected; }
    bool hasConfig() const { return m_hasConfig; }
    bool viewerOpen() const { return m_viewerOpen; }
    QVariantList viewerItems() const { return m_viewerItems; }
    int viewerIndex() const { return m_viewerIndex; }
    bool editorOpen() const { return m_editorOpen; }
    QString editingSource() const { return m_editingSource; }
    bool settingsOpen() const { return m_settingsOpen; }
    bool albumDetailOpen() const { return m_albumDetailOpen; }

    // ---- QML 可调用接口 ----
    Q_INVOKABLE void testConnection(const QString &url, const QString &user,
                                    const QString &password, bool allowInsecure);
    Q_INVOKABLE void saveConnection(const QString &url, const QString &user,
                                    const QString &password, bool allowInsecure);
    Q_INVOKABLE void disconnectServer();

    Q_INVOKABLE void refreshAlbums();
    Q_INVOKABLE void refreshPhotos();
    Q_INVOKABLE void openAlbum(const QString &albumId);
    Q_INVOKABLE void closeAlbumDetail();
    Q_INVOKABLE void openViewer(const QVariantList &items, int index);
    Q_INVOKABLE void closeViewer();
    Q_INVOKABLE void viewerNext();
    Q_INVOKABLE void viewerPrevious();
    Q_INVOKABLE void openEditor(const QString &sourcePath);
    Q_INVOKABLE void closeEditor();
    Q_INVOKABLE void openSettings();
    Q_INVOKABLE void closeSettings();
    Q_INVOKABLE void refreshAlbumDetail();
    Q_INVOKABLE void createAlbum(const QString &name);
    Q_INVOKABLE void renameAlbum(const QString &albumId, const QString &newName);
    Q_INVOKABLE void deleteAlbum(const QString &albumId);
    Q_INVOKABLE void setAlbumCover(const QString &albumId, const QString &mediaId);

    Q_INVOKABLE void syncAlbumById(const QString &albumId);
    Q_INVOKABLE void downloadAlbumById(const QString &albumId);
    Q_INVOKABLE void syncAll();
    Q_INVOKABLE void pauseSync();
    Q_INVOKABLE void resumeSync();
    Q_INVOKABLE void cancelSync();
    Q_INVOKABLE void retryFailed();

    Q_INVOKABLE void search(const QString &text);
    Q_INVOKABLE QString thumbnailFor(const QString &mediaId);
    Q_INVOKABLE void requestThumbnail(const QString &mediaId, const QString &sourcePath, bool isVideo);
    // 缩略图缓存（QML 单例 MediaCaches 的 C++ 替代）
    Q_INVOKABLE QString thumbUrl(const QString &mediaId);
    Q_INVOKABLE void ensureThumbnail(const QString &mediaId, const QString &sourcePath, bool isVideo);
    Q_PROPERTY(int thumbRevision READ thumbRevision NOTIFY thumbRevisionChanged)

    Q_INVOKABLE void deleteMedia(const QVariantList &mediaIds, bool fromDevice, bool fromCloud);
    Q_INVOKABLE void moveMediaToAlbum(const QVariantList &mediaIds, const QString &albumId);
    Q_INVOKABLE void setMediaDate(const QVariantList &mediaIds, const QString &isoDateTime);
    Q_INVOKABLE void downloadOriginal(const QString &mediaId);
    Q_INVOKABLE QString mediaInfo(const QString &mediaId);

    Q_INVOKABLE bool editImage(const QString &sourcePath);
    Q_INVOKABLE bool saveEditedCopy(const QString &destPath);
    Q_INVOKABLE void applyEdit(const QVariantMap &params);
    Q_INVOKABLE void autoEnhanceImage();
    Q_INVOKABLE void cropImage(int x, int y, int w, int h);
    Q_INVOKABLE void rotateImage(int degrees);
    Q_INVOKABLE void flipImage(bool horizontal);
    Q_INVOKABLE void applyImageFilter(const QString &name, double strength);
    Q_INVOKABLE void undoEdit();
    Q_INVOKABLE QVariant editedPreview();

    Q_INVOKABLE qint64 cacheSize();
    Q_INVOKABLE void clearCache();

    Q_INVOKABLE QString formatBytes(qint64 bytes) const;
    Q_INVOKABLE QString formatDuration(int seconds) const;

    // 平台
    Q_INVOKABLE void shareLocalFile(const QString &path);
    Q_INVOKABLE QString cameraDir() const;
    Q_INVOKABLE QString picturesDir() const;
    Q_INVOKABLE QString screenshotsDir() const;
    Q_INVOKABLE QString appDataDir() const;

    // 主题与通用设置（AppSettings 表）
    Q_INVOKABLE bool isDarkTheme() const;
    Q_INVOKABLE void setDarkTheme(bool dark);
    int thumbRevision() const { return m_thumbRevision; }
    Q_INVOKABLE QString setting(const QString &key, const QString &def = QString()) const;
    Q_INVOKABLE void setSetting(const QString &key, const QString &value);

signals:
    void albumsChanged();
    void photosChanged();
    void searchChanged();
    void syncTasksChanged();
    void currentAlbumChanged();
    void syncStatusTextChanged();
    void serverConnectedChanged();
    void configChanged();
    void toast(const QString &message);
    void connectionTested(bool ok, const QString &message);
    void editorPreviewChanged();
    void editorError(const QString &message);
    void thumbnailReady(const QString &mediaId, const QString &filePath);
    void viewerChanged();
    void editorChanged();
    void settingsChanged();
    void albumDetailChanged();
    void darkThemeChanged();
    void thumbRevisionChanged();

private:
    void buildPhotoGroups();
    void loadConfigFromSecret();
    void updateSyncStatusText();

    WebDAVClient *m_client = nullptr;
    SyncManager *m_sync = nullptr;
    ThumbnailGenerator *m_thumbnails = nullptr;
    CacheManager *m_cache = nullptr;
    PhotoEditor *m_editor = nullptr;
    PlatformService *m_platform = nullptr;

    QVariantList m_photoGroups;
    QVariantList m_searchResults;
    QVariantList m_albumsCache;
    QString m_currentAlbumId;
    QString m_syncStatusText;
    bool m_serverConnected = false;
    bool m_hasConfig = false;
    QString m_dataDir;
    // 查看器
    bool m_viewerOpen = false;
    QVariantList m_viewerItems;
    int m_viewerIndex = 0;
    // 编辑器
    bool m_editorOpen = false;
    QString m_editingSource;
    // 设置页
    bool m_settingsOpen = false;
    // 相册详情
    bool m_albumDetailOpen = false;
    // 缩略图缓存
    QHash<QString, QString> m_thumbCache;
    int m_thumbRevision = 0;
};
