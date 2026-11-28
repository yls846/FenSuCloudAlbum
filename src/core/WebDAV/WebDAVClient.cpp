#include "WebDAV/WebDAVClient.h"

#include <QXmlStreamReader>
#include <QNetworkRequest>
#include <QSslError>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QDebug>
#include <QVariantMap>

namespace {
// PROPFIND 请求体
QByteArray propfindBody()
{
    return QByteArrayLiteral(
        "<?xml version=\"1.0\" encoding=\"utf-8\"?>"
        "<d:propfind xmlns:d=\"DAV:\">"
        "<d:prop>"
        "<d:resourcetype/><d:getcontentlength/><d:getlastmodified/>"
        "<d:getetag/><d:getcontenttype/><d:displayname/>"
        "</d:prop>"
        "</d:propfind>");
}

QString errorMessage(WebDAVClient::Error e)
{
    switch (e) {
    case WebDAVClient::Error::AuthFailed: return WebDAVClient::tr("认证失败，请检查用户名或密码");
    case WebDAVClient::Error::Timeout: return WebDAVClient::tr("连接超时");
    case WebDAVClient::Error::TlsError: return WebDAVClient::tr("TLS 证书错误");
    case WebDAVClient::Error::NotFound: return WebDAVClient::tr("资源不存在");
    case WebDAVClient::Error::Conflict: return WebDAVClient::tr("资源冲突");
    case WebDAVClient::Error::PayloadTooLarge: return WebDAVClient::tr("服务器拒绝：文件过大");
    case WebDAVClient::Error::QuotaExceeded: return WebDAVClient::tr("服务器存储空间不足");
    case WebDAVClient::Error::ServerError: return WebDAVClient::tr("服务器内部错误");
    case WebDAVClient::Error::Network: return WebDAVClient::tr("网络错误");
    default: return WebDAVClient::tr("未知错误");
    }
}
}

WebDAVClient::WebDAVClient(QObject *parent)
    : QObject(parent)
{
    // 连接 sslErrors：按配置决定忽略或中止
    connect(&m_nam, &QNetworkAccessManager::sslErrors, this,
            [this](QNetworkReply *reply, const QList<QSslError> &errors) {
        if (m_allowInsecureTls) {
            reply->ignoreSslErrors();
        } else {
            m_lastErrorString = tr("TLS 证书错误：%1").arg(errors.first().errorString());
            reply->abort();
        }
    });
}

void WebDAVClient::setCredentials(const QUrl &baseUrl, const QString &user,
                                  const QString &password, bool allowInsecureTls)
{
    m_baseUrl = baseUrl;
    m_user = user;
    m_password = password;
    m_allowInsecureTls = allowInsecureTls;
    m_configured = baseUrl.isValid();
}

QUrl WebDAVClient::urlFor(const QString &path) const
{
    QUrl u = m_baseUrl;
    QString base = u.path();
    while (base.endsWith(QLatin1Char('/')))
        base.chop(1);
    QString p = path;
    while (p.endsWith(QLatin1Char('/')) && p.size() > 1)
        p.chop(1);
    if (!p.startsWith(QLatin1Char('/')))
        p.prepend(QLatin1Char('/'));
    // 逐段百分号编码，防止特殊字符与路径穿越
    const QStringList parts = p.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    QStringList enc;
    for (const QString &part : parts) {
        if (part == QLatin1String("."))
            continue;
        if (part == QLatin1String(".."))   // 路径穿越防护
            continue;
        enc << QString::fromLatin1(QUrl::toPercentEncoding(part, "/"));
    }
    u.setPath(base + QLatin1Char('/') + enc.join(QLatin1Char('/')));
    return u;
}

QString WebDAVClient::joinPath(const QString &a, const QString &b) const
{
    if (a.isEmpty())
        return b;
    if (b.isEmpty())
        return a;
    QString x = a;
    while (x.endsWith(QLatin1Char('/')))
        x.chop(1);
    return x + QLatin1Char('/') + b;
}

QNetworkRequest WebDAVClient::makeRequest(const QString &path, const QByteArray &method) const
{
    Q_UNUSED(method)
    QNetworkRequest req(urlFor(path));
    // Basic 认证；密码只在内存中，不记录日志
    if (!m_user.isEmpty()) {
        const QByteArray token = (m_user + QLatin1Char(':') + m_password).toUtf8().toBase64();
        req.setRawHeader("Authorization", "Basic " + token);
    }
    req.setRawHeader("User-Agent", "FenSuCloudAlbum/0.1");
    req.setTransferTimeout(60000);      // 60s 无数据视为超时
    return req;
}

WebDAVClient::Error WebDAVClient::errorFromReply(QNetworkReply *reply) const
{
    switch (reply->error()) {
    case QNetworkReply::NoError:
        return Error::None;
    case QNetworkReply::AuthenticationRequiredError:
        return Error::AuthFailed;
    case QNetworkReply::TimeoutError:
        return Error::Timeout;
    case QNetworkReply::SslHandshakeFailedError:
        return Error::TlsError;
    case QNetworkReply::ContentNotFoundError:
        return Error::NotFound;
    case QNetworkReply::ContentConflictError:
        return Error::Conflict;
    default:
        break;
    }
    const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (code == 401 || code == 403)
        return Error::AuthFailed;
    if (code == 404)
        return Error::NotFound;
    if (code == 416)
        return Error::RangeNotSupported;
    if (code == 413)
        return Error::PayloadTooLarge;
    if (code == 507)
        return Error::QuotaExceeded;
    if (code >= 500)
        return Error::ServerError;
    if (reply->error() != QNetworkReply::NoError)
        return Error::Network;
    return Error::Unknown;
}

void WebDAVClient::testConnection()
{
    if (!m_configured) {
        emit connected(false, tr("未配置服务器"));
        return;
    }
    QNetworkRequest req = makeRequest(QStringLiteral("/"), QByteArrayLiteral("PROPFIND"));
    req.setRawHeader("Depth", "0");
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/xml"));
    QNetworkReply *reply = m_nam.sendCustomRequest(req, QByteArrayLiteral("PROPFIND"), propfindBody());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (code >= 200 && code < 300) {
            emit connected(true, tr("连接成功"));
        } else {
            const QString msg = tr("连接失败（HTTP %1）：%2")
                .arg(code).arg(errorMessage(errorFromReply(reply)));
            emit connected(false, msg);
        }
    });
}

void WebDAVClient::propfind(const QString &path, int depth)
{
    QNetworkRequest req = makeRequest(path, QByteArrayLiteral("PROPFIND"));
    req.setRawHeader("Depth", QByteArray::number(depth));
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/xml"));
    QNetworkReply *reply = m_nam.sendCustomRequest(req, QByteArrayLiteral("PROPFIND"), propfindBody());
    const QString p = path;
    connect(reply, &QNetworkReply::finished, this, [this, reply, p]() {
        reply->deleteLater();
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (code == 207) {
            // Multi-Status
            QXmlStreamReader xml(reply);
            QVariantList entries;
            QString curHref;
            DavEntry cur;
            while (!xml.atEnd()) {
                xml.readNext();
                if (xml.isStartElement()) {
                    const QString name = xml.name().toString();
                    if (name == QLatin1String("response")) {
                        cur = DavEntry{};
                        curHref.clear();
                    } else if (name == QLatin1String("href")) {
                        curHref = xml.readElementText();
                    } else if (name == QLatin1String("collection")) {
                        cur.isDir = true;
                    } else if (name == QLatin1String("getcontentlength")) {
                        cur.size = xml.readElementText().toLongLong();
                    } else if (name == QLatin1String("getlastmodified")) {
                        cur.modified = QDateTime::fromString(xml.readElementText(), Qt::RFC2822Date);
                    } else if (name == QLatin1String("getetag")) {
                        cur.etag = xml.readElementText();
                    } else if (name == QLatin1String("getcontenttype")) {
                        cur.contentType = xml.readElementText();
                    } else if (name == QLatin1String("displayname")) {
                        cur.name = xml.readElementText();
                    }
                } else if (xml.isEndElement() && xml.name() == QLatin1String("response")) {
                    if (!curHref.isEmpty()) {
                        // href 是相对根路径的百分号编码 URL
                        QString rel = QUrl::fromPercentEncoding(curHref.toUtf8());
                        cur.path = rel;
                        if (cur.name.isEmpty())
                            cur.name = QFileInfo(rel).fileName();
                        QVariantMap map;
                        map[QStringLiteral("name")] = cur.name;
                        map[QStringLiteral("path")] = cur.path;
                        map[QStringLiteral("isDir")] = cur.isDir;
                        map[QStringLiteral("size")] = cur.size;
                        map[QStringLiteral("modified")] = cur.modified.isValid()
                            ? cur.modified.toString(Qt::ISODate) : QString();
                        map[QStringLiteral("etag")] = cur.etag;
                        map[QStringLiteral("contentType")] = cur.contentType;
                        entries.append(map);
                    }
                }
            }
            emit entriesListed(p, entries, true, QString());
        } else if (code == 404) {
            emit entriesListed(p, {}, false, tr("目录不存在"));
        } else {
            emit entriesListed(p, {}, false, errorMessage(errorFromReply(reply)));
        }
    });
}

void WebDAVClient::mkcol(const QString &path)
{
    QNetworkRequest req = makeRequest(path, QByteArrayLiteral("MKCOL"));
    QNetworkReply *reply = m_nam.sendCustomRequest(req, QByteArrayLiteral("MKCOL"));
    connect(reply, &QNetworkReply::finished, this, [this, reply, path]() {
        reply->deleteLater();
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool ok = (code >= 200 && code < 300) || code == 405;   // 405 = 已存在
        emit operationFinished(QStringLiteral("mkcol"), path, ok,
                               ok ? QString() : errorMessage(errorFromReply(reply)));
    });
}

void WebDAVClient::remove(const QString &path)
{
    QNetworkRequest req = makeRequest(path, QByteArrayLiteral("DELETE"));
    QNetworkReply *reply = m_nam.sendCustomRequest(req, QByteArrayLiteral("DELETE"));
    connect(reply, &QNetworkReply::finished, this, [this, reply, path]() {
        reply->deleteLater();
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool ok = (code >= 200 && code < 300) || code == 404;   // 404 = 本就不存在
        emit operationFinished(QStringLiteral("delete"), path, ok,
                               ok ? QString() : errorMessage(errorFromReply(reply)));
    });
}

void WebDAVClient::move(const QString &from, const QString &to)
{
    QNetworkRequest req = makeRequest(from, QByteArrayLiteral("MOVE"));
    req.setRawHeader("Destination", urlFor(to).toString().toUtf8());
    req.setRawHeader("Overwrite", "F");
    QNetworkReply *reply = m_nam.sendCustomRequest(req, QByteArrayLiteral("MOVE"));
    connect(reply, &QNetworkReply::finished, this, [this, reply, from]() {
        reply->deleteLater();
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool ok = (code >= 200 && code < 300);
        emit operationFinished(QStringLiteral("move"), from, ok,
                               ok ? QString() : errorMessage(errorFromReply(reply)));
    });
}

void WebDAVClient::copy(const QString &from, const QString &to)
{
    QNetworkRequest req = makeRequest(from, QByteArrayLiteral("COPY"));
    req.setRawHeader("Destination", urlFor(to).toString().toUtf8());
    req.setRawHeader("Overwrite", "F");
    QNetworkReply *reply = m_nam.sendCustomRequest(req, QByteArrayLiteral("COPY"));
    connect(reply, &QNetworkReply::finished, this, [this, reply, from]() {
        reply->deleteLater();
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool ok = (code >= 200 && code < 300);
        emit operationFinished(QStringLiteral("copy"), from, ok,
                               ok ? QString() : errorMessage(errorFromReply(reply)));
    });
}

void WebDAVClient::head(const QString &path)
{
    QNetworkRequest req = makeRequest(path, QByteArrayLiteral("HEAD"));
    QNetworkReply *reply = m_nam.head(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, path]() {
        reply->deleteLater();
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool ok = (code >= 200 && code < 300);
        const qint64 size = reply->header(QNetworkRequest::ContentLengthHeader).toLongLong();
        const QString etag = QString::fromLatin1(reply->rawHeader("ETag"));
        emit headResult(path, ok, size, etag, ok);
    });
}

// ==================== 大文件流式传输 ====================

void WebDAVClient::upload(const QString &localPath, const QString &remotePath, qint64 resumeFrom)
{
    auto *file = new QFile(localPath);
    if (!file->open(QIODevice::ReadOnly)) {
        emit transferFinished(QStringLiteral("upload"), remotePath, localPath, false,
                              tr("无法读取本地文件"));
        delete file;
        return;
    }
    const qint64 fileSize = file->size();
    qint64 offset = resumeFrom;
    if (offset < 0 || offset > fileSize)
        offset = 0;
    if (offset > 0 && !file->seek(offset)) {
        file->close();
        delete file;
        emit transferFinished(QStringLiteral("upload"), remotePath, localPath, false,
                              tr("断点定位失败"));
        return;
    }

    QNetworkRequest req = makeRequest(remotePath, QByteArrayLiteral("PUT"));
    req.setHeader(QNetworkRequest::ContentTypeHeader,
                  QMimeDatabase().mimeTypeForFile(localPath).name());
    if (offset > 0) {
        // 尝试断点续传：Content-Range
        req.setRawHeader("Content-Range",
                         QByteArray("bytes ") + QByteArray::number(offset) + QByteArrayLiteral("-")
                         + QByteArray::number(fileSize - 1) + QByteArrayLiteral("/")
                         + QByteArray::number(fileSize));
    }
    req.setHeader(QNetworkRequest::ContentLengthHeader, fileSize - offset);

    QNetworkReply *reply = m_nam.put(req, file);
    // QNAM 不接管 file 生命周期；由 Transfer 记录并在 finished 时删除
    Transfer t;
    t.operation = QStringLiteral("upload");
    t.remotePath = remotePath;
    t.localPath = localPath;
    t.file = file;
    t.offset = offset;
    t.total = fileSize;
    m_transfers.insert(reply, t);

    connect(reply, &QNetworkReply::uploadProgress, this,
            [this, reply](qint64 sent, qint64 total) {
        if (!m_transfers.contains(reply))
            return;
        const Transfer &t = m_transfers[reply];
        emit uploadProgress(t.remotePath, t.offset + sent, t.total);
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (!m_transfers.contains(reply)) {
            reply->deleteLater();
            return;
        }
        Transfer t = m_transfers.take(reply);
        reply->deleteLater();
        if (t.file) {
            t.file->close();
            delete t.file;
        }
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool ok = (code >= 200 && code < 300);
        QString msg;
        if (!ok) {
            Error e = errorFromReply(reply);
            msg = errorMessage(e);
            if (e == Error::ServerError && t.offset > 0)
                msg = tr("服务器不支持断点续传，将从头重试");
        }
        emit transferFinished(QStringLiteral("upload"), t.remotePath, t.localPath, ok, msg);
    });
}

void WebDAVClient::download(const QString &remotePath, const QString &localPath, qint64 resumeFrom)
{
    auto *file = new QFile(localPath);
    QIODevice::OpenMode mode = QIODevice::WriteOnly;
    qint64 offset = 0;
    if (resumeFrom > 0 && QFileInfo::exists(localPath)
        && QFileInfo(localPath).size() == resumeFrom) {
        mode |= QIODevice::Append;
        offset = resumeFrom;
    }
    if (!file->open(mode)) {
        emit transferFinished(QStringLiteral("download"), remotePath, localPath, false,
                              tr("无法写入本地文件"));
        delete file;
        return;
    }

    QNetworkRequest req = makeRequest(remotePath, QByteArrayLiteral("GET"));
    if (offset > 0)
        req.setRawHeader("Range", QByteArray("bytes=") + QByteArray::number(offset) + QByteArrayLiteral("-"));

    QNetworkReply *reply = m_nam.get(req);
    Transfer t;
    t.operation = QStringLiteral("download");
    t.remotePath = remotePath;
    t.localPath = localPath;
    t.file = file;
    t.offset = offset;
    t.total = 0;
    m_transfers.insert(reply, t);

    connect(reply, &QNetworkReply::readyRead, this, [this, reply]() {
        if (!m_transfers.contains(reply))
            return;
        Transfer &t = m_transfers[reply];
        const QByteArray chunk = reply->read(8 * 1024 * 1024);   // 8MB 块写入
        if (t.file)
            t.file->write(chunk);
    });
    connect(reply, &QNetworkReply::downloadProgress, this,
            [this, reply](qint64 received, qint64 total) {
        if (!m_transfers.contains(reply))
            return;
        const Transfer &t = m_transfers[reply];
        emit downloadProgress(t.remotePath, t.offset + received, t.offset + total);
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (!m_transfers.contains(reply)) {
            reply->deleteLater();
            return;
        }
        Transfer t = m_transfers.take(reply);
        reply->deleteLater();
        if (t.file) {
            t.file->close();
            delete t.file;
        }
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        bool ok = (code >= 200 && code < 300);
        QString msg;
        if (!ok) {
            Error e = errorFromReply(reply);
            msg = errorMessage(e);
            // 服务器忽略 Range（返回 200 而非 206）说明不支持续传，且已从头重写文件
            if (e == Error::RangeNotSupported)
                msg = tr("服务器不支持断点续传");
        }
        emit transferFinished(QStringLiteral("download"), t.remotePath, t.localPath, ok, msg);
    });
}

void WebDAVClient::cancelTransfers()
{
    const auto replies = m_transfers.keys();
    for (QNetworkReply *reply : replies) {
        Transfer t = m_transfers.take(reply);
        reply->abort();
        reply->deleteLater();
        if (t.file) {
            t.file->close();
            delete t.file;
        }
    }
}
