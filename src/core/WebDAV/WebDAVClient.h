#pragma once

#include <QObject>
#include <QUrl>
#include <QString>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QDateTime>
#include <QHash>
#include <QSet>
#include <QFile>

// WebDAV 远端条目（PROPFIND 结果）
struct DavEntry {
    QString name;
    QString path;          // 相对根目录的路径，如 "Photos/动漫/001.jpg"
    bool isDir = false;
    qint64 size = 0;
    QDateTime modified;
    QString etag;
    QString contentType;
};

// WebDAV 客户端。
// 认证信息只保存在私有成员中，绝不写入日志。
// 所有操作异步；大文件使用 QIODevice 流式传输，绝不 readAll 整个文件。
class WebDAVClient : public QObject
{
    Q_OBJECT
public:
    enum class Error {
        None,
        Network,
        Timeout,
        AuthFailed,
        TlsError,
        NotFound,
        Conflict,
        QuotaExceeded,
        PayloadTooLarge,
        RangeNotSupported,
        ServerError,
        Unknown
    };
    Q_ENUM(Error)

    explicit WebDAVClient(QObject *parent = nullptr);

    void setCredentials(const QUrl &baseUrl, const QString &user, const QString &password, bool allowInsecureTls);
    bool isConfigured() const { return m_configured; }
    QString lastErrorString() const { return m_lastErrorString; }

    // ---- 元数据操作 ----
    Q_INVOKABLE void testConnection();
    Q_INVOKABLE void propfind(const QString &path, int depth = 1);
    Q_INVOKABLE void mkcol(const QString &path);
    Q_INVOKABLE void remove(const QString &path);
    Q_INVOKABLE void move(const QString &from, const QString &to);
    Q_INVOKABLE void copy(const QString &from, const QString &to);
    Q_INVOKABLE void head(const QString &path);

    // ---- 大文件传输（流式）----
    // resumeFrom > 0 时尝试断点续传（Range / Content-Range）
    Q_INVOKABLE void upload(const QString &localPath, const QString &remotePath, qint64 resumeFrom = 0);
    Q_INVOKABLE void download(const QString &remotePath, const QString &localPath, qint64 resumeFrom = 0);
    Q_INVOKABLE void cancelTransfers();

signals:
    void connected(bool ok, const QString &message);
    void entriesListed(const QString &path, const QVariantList &entries, bool ok, const QString &message);
    void headResult(const QString &path, bool exists, qint64 size, const QString &etag, bool ok);
    void operationFinished(const QString &operation, const QString &path, bool ok, const QString &message);
    void uploadProgress(const QString &remotePath, qint64 bytesSent, qint64 bytesTotal);
    void downloadProgress(const QString &remotePath, qint64 bytesReceived, qint64 bytesTotal);
    void transferFinished(const QString &operation, const QString &remotePath,
                          const QString &localPath, bool ok, const QString &message);

private:
    QNetworkRequest makeRequest(const QString &path, const QByteArray &method) const;
    QUrl urlFor(const QString &path) const;
    QString joinPath(const QString &a, const QString &b) const;
    void handleReplyError(QNetworkReply *reply, const QString &context);
    Error errorFromReply(QNetworkReply *reply) const;
    void emitEntryList(QNetworkReply *reply, const QString &path);

    // 大文件传输内部状态
    struct Transfer {
        QString operation;       // "upload" | "download"
        QString remotePath;
        QString localPath;
        QFile *file = nullptr;   // 流式读取/写入
        qint64 offset = 0;       // 已传输字节（断点）
        qint64 total = 0;
    };

    QNetworkAccessManager m_nam;
    QUrl m_baseUrl;
    QString m_user;
    QString m_password;
    bool m_allowInsecureTls = false;
    bool m_configured = false;
    QString m_lastErrorString;
    QHash<QNetworkReply *, Transfer> m_transfers;
    QHash<QNetworkReply *, QString> m_pendingOps;
};
