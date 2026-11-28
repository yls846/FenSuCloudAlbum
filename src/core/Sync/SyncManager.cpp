#include "Sync/SyncManager.h"
#include "WebDAV/WebDAVClient.h"
#include "Database/DatabaseManager.h"
#include "Database/MediaRepository.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QFileInfo>
#include <QDir>
#include <QUuid>
#include <QDebug>
#include <QVariantMap>
#include <QDateTime>

namespace {
QString now()
{
    return QDateTime::currentDateTime().toString(Qt::ISODate);
}
}

SyncManager::SyncManager(QObject *parent)
    : QObject(parent)
{
    connect(&m_retryTimer, &QTimer::timeout, this, [this]() {
        if (!m_paused)
            pump();
    });
}

void SyncManager::setWebDAVClient(WebDAVClient *client)
{
    m_client = client;
    if (!client)
        return;
    connect(client, &WebDAVClient::operationFinished, this,
            [this](const QString &op, const QString &path, bool ok, const QString &msg) {
        // 找到对应的 RUNNING 任务
        for (auto it = m_tasks.begin(); it != m_tasks.end(); ++it) {
            SyncTask &t = it.value();
            if (t.status != QLatin1String("RUNNING"))
                continue;
            const bool match = (op == QLatin1String("mkcol") && t.type == QLatin1String("mkcol") && t.remotePath == path)
                || (op == QLatin1String("delete") && t.type == QLatin1String("delete") && t.remotePath == path)
                || (op == QLatin1String("move") && t.type == QLatin1String("move") && t.remotePath == path);
            if (match) {
                finishTask(t.id, ok, msg);
                return;
            }
        }
    });
    connect(client, &WebDAVClient::transferFinished, this,
            [this](const QString &op, const QString &remotePath, const QString &localPath,
                   bool ok, const QString &msg) {
        Q_UNUSED(localPath)
        for (auto it = m_tasks.begin(); it != m_tasks.end(); ++it) {
            SyncTask &t = it.value();
            if (t.status != QLatin1String("RUNNING"))
                continue;
            const bool match = (op == QLatin1String("upload") && t.type == QLatin1String("upload") && t.remotePath == remotePath)
                || (op == QLatin1String("download") && t.type == QLatin1String("download") && t.remotePath == remotePath);
            if (match) {
                finishTask(t.id, ok, msg);
                emit transferComplete(op, remotePath, ok);
                return;
            }
        }
    });
    connect(client, &WebDAVClient::uploadProgress, this,
            [this](const QString &remotePath, qint64 sent, qint64 total) {
        for (auto it = m_tasks.begin(); it != m_tasks.end(); ++it) {
            SyncTask &t = it.value();
            if (t.status == QLatin1String("RUNNING") && t.type == QLatin1String("upload") && t.remotePath == remotePath) {
                t.bytesDone = sent;
                t.bytesTotal = total;
                emit progressChanged(int(sent), int(total), 0, 0);
                emit albumProgress(t.albumName, int(sent), int(total));
                return;
            }
        }
    });
    connect(client, &WebDAVClient::downloadProgress, this,
            [this](const QString &remotePath, qint64 got, qint64 total) {
        for (auto it = m_tasks.begin(); it != m_tasks.end(); ++it) {
            SyncTask &t = it.value();
            if (t.status == QLatin1String("RUNNING") && t.type == QLatin1String("download") && t.remotePath == remotePath) {
                t.bytesDone = got;
                t.bytesTotal = total;
                emit progressChanged(int(got), int(total), 0, 0);
                emit albumProgress(t.albumName, int(got), int(total));
                return;
            }
        }
    });
}

void SyncManager::initialize()
{
    // 恢复上次未完成任务：RUNNING 归回 PENDING（App 被杀死后的恢复）
    QSqlDatabase db = DatabaseManager::instance().database();
    QSqlQuery q(db);
    if (!q.exec(QStringLiteral(
            "SELECT id, task_type, album_id, album_name, file_name, local_path, remote_path,"
            " status, bytes_done, bytes_total, retry_count, error_message FROM SyncTasks"
            " WHERE status IN ('PENDING','RUNNING','PAUSED') ORDER BY created_at ASC")))
        return;
    while (q.next()) {
        SyncTask t;
        t.id = q.value(0).toString();
        t.type = q.value(1).toString();
        t.albumId = q.value(2).toString();
        t.albumName = q.value(3).toString();
        t.fileName = q.value(4).toString();
        t.localPath = q.value(5).toString();
        t.remotePath = q.value(6).toString();
        t.status = QStringLiteral("PENDING");   // 重启后回到待执行
        t.bytesDone = q.value(8).toLongLong();
        t.bytesTotal = q.value(9).toLongLong();
        t.retryCount = q.value(10).toInt();
        t.errorMessage = q.value(11).toString();
        m_tasks.insert(t.id, t);
        m_queue.enqueue(t.id);
        persist(t);
    }
    if (!m_queue.isEmpty())
        emit statusMessage(tr("已恢复 %1 个未完成同步任务").arg(m_queue.size()));
    pump();
}

void SyncManager::enqueue(const SyncTask &t)
{
    m_tasks.insert(t.id, t);
    m_queue.enqueue(t.id);
    persist(t);
    emit tasksChanged();
    pump();
}

void SyncManager::persist(const SyncTask &t)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral(R"(
        INSERT INTO SyncTasks (id, task_type, album_id, album_name, file_name, local_path,
                               remote_path, status, bytes_done, bytes_total, retry_count,
                               error_message, created_at, updated_at)
        VALUES (:id, :type, :album, :album_name, :file, :local, :remote, :status, :done,
                :total, :retry, :error, :created, :updated)
        ON CONFLICT(id) DO UPDATE SET
            status=excluded.status, bytes_done=excluded.bytes_done, bytes_total=excluded.bytes_total,
            retry_count=excluded.retry_count, error_message=excluded.error_message, updated_at=excluded.updated_at
    )"));
    q.bindValue(QStringLiteral(":id"), t.id);
    q.bindValue(QStringLiteral(":type"), t.type);
    q.bindValue(QStringLiteral(":album"), t.albumId);
    q.bindValue(QStringLiteral(":album_name"), t.albumName);
    q.bindValue(QStringLiteral(":file"), t.fileName);
    q.bindValue(QStringLiteral(":local"), t.localPath);
    q.bindValue(QStringLiteral(":remote"), t.remotePath);
    q.bindValue(QStringLiteral(":status"), t.status);
    q.bindValue(QStringLiteral(":done"), t.bytesDone);
    q.bindValue(QStringLiteral(":total"), t.bytesTotal);
    q.bindValue(QStringLiteral(":retry"), t.retryCount);
    q.bindValue(QStringLiteral(":error"), t.errorMessage);
    q.bindValue(QStringLiteral(":created"), t.createdAt.isValid() ? t.createdAt.toString(Qt::ISODate) : now());
    q.bindValue(QStringLiteral(":updated"), now());
    if (!q.exec())
        qWarning() << "persist task failed:" << q.lastError().text();
}

void SyncManager::pump()
{
    if (m_paused || !m_client)
        return;
    while (m_running.size() < kMaxConcurrent && !m_queue.isEmpty()) {
        const QString id = m_queue.dequeue();
        if (!m_tasks.contains(id))
            continue;
        SyncTask &t = m_tasks[id];
        if (t.status == QLatin1String("CANCELED"))
            continue;
        startTask(id);
    }
}

void SyncManager::startTask(const QString &taskId)
{
    SyncTask &t = m_tasks[taskId];
    t.status = QStringLiteral("RUNNING");
    t.retryCount++;
    persist(t);
    m_running.insert(taskId);
    emit tasksChanged();

    if (t.type == QLatin1String("mkcol")) {
        m_client->mkcol(t.remotePath);
    } else if (t.type == QLatin1String("delete")) {
        m_client->remove(t.remotePath);
    } else if (t.type == QLatin1String("move")) {
        m_client->move(t.localPath /*from=remote source*/, t.remotePath);
    } else if (t.type == QLatin1String("upload")) {
        markMediaStatus(t, QStringLiteral("UPLOADING"));
        // 有断点信息则续传
        const qint64 resume = (t.bytesDone > 0 && t.bytesDone < t.bytesTotal) ? t.bytesDone : 0;
        m_client->upload(t.localPath, t.remotePath, resume);
    } else if (t.type == QLatin1String("download")) {
        markMediaStatus(t, QStringLiteral("DOWNLOADING"));
        const qint64 resume = (t.bytesDone > 0 && t.bytesDone < t.bytesTotal) ? t.bytesDone : 0;
        m_client->download(t.remotePath, t.localPath, resume);
    }
}

void SyncManager::finishTask(const QString &taskId, bool ok, const QString &error)
{
    if (!m_tasks.contains(taskId))
        return;
    SyncTask &t = m_tasks[taskId];
    m_running.remove(taskId);

    if (ok) {
        t.status = QStringLiteral("DONE");
        t.errorMessage.clear();
        persist(t);
        emit tasksChanged();
        // 清理持久化行：DONE 任务只保留在内存中统计，不必常驻表
        QSqlQuery q(DatabaseManager::instance().database());
        q.prepare(QStringLiteral("DELETE FROM SyncTasks WHERE id = :id"));
        q.bindValue(QStringLiteral(":id"), t.id);
        q.exec();
        markMediaStatus(t, QStringLiteral("SYNCED"));
    } else {
        if (t.retryCount >= kMaxRetries) {
            t.status = QStringLiteral("FAILED");
            t.errorMessage = error;
            markMediaStatus(t, QStringLiteral("ERROR"));
        } else {
            t.status = QStringLiteral("PENDING");
            t.errorMessage = error;
            scheduleRetry(taskId);
        }
        persist(t);
        emit tasksChanged();
    }
    emit progressChanged(0, 0, 0, 0);
    pump();
}

void SyncManager::scheduleRetry(const QString &taskId)
{
    // 有限次数指数退避：2s, 4s, 8s, 16s, 32s（封顶 60s）
    const SyncTask &t = m_tasks[taskId];
    const int base = 2000 * (1 << (t.retryCount - 1));
    const int delay = qMin(base, 60000);
    QTimer::singleShot(delay, this, [this, taskId]() {
        if (!m_tasks.contains(taskId))
            return;
        SyncTask &t2 = m_tasks[taskId];
        if (t2.status == QLatin1String("PENDING") && !m_paused) {
            m_queue.enqueue(taskId);
            emit tasksChanged();
            pump();
        }
    });
}

void SyncManager::markMediaStatus(const SyncTask &t, const QString &status)
{
    if (t.type == QLatin1String("upload")) {
        Media m = MediaRepository::byId(t.albumId);
        Q_UNUSED(m)
        MediaRepository::setSyncStatusByRemotePath(t.remotePath, status);
    } else if (t.type == QLatin1String("download")) {
        MediaRepository::setSyncStatusByRemotePath(t.remotePath, status);
    }
}

// ==================== 文件夹级同步 ====================

void SyncManager::syncAlbum(const QString &albumId, const QString &albumName,
                            const QString &localDir, const QString &remoteDir)
{
    if (!m_client)
        return;
    // 1) 确保远端目录存在
    SyncTask mk;
    mk.id = QUuid::createUuid().toString();
    mk.type = QStringLiteral("mkcol");
    mk.albumId = albumId;
    mk.albumName = albumName;
    mk.remotePath = remoteDir;
    mk.status = QStringLiteral("PENDING");
    mk.createdAt = QDateTime::currentDateTime();
    enqueue(mk);

    // 2) 检查远端现有文件
    m_client->propfind(remoteDir, 1);
    connect(m_client, &WebDAVClient::entriesListed, this,
            [this, albumId, albumName, localDir, remoteDir](const QString &path,
                    const QVariantList &entries, bool ok, const QString &) {
        if (path != remoteDir || !ok)
            return;
        QSet<QString> remoteFiles;
        for (const QVariant &v : entries) {
            const QVariantMap e = v.toMap();
            if (!e.value(QStringLiteral("isDir")).toBool())
                remoteFiles.insert(e.value(QStringLiteral("name")).toString());
        }
        // 3) 本地文件逐个入队上传（文件夹逻辑单元）
        QDir dir(localDir);
        if (!dir.exists())
            return;
        const QFileInfoList files = dir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot);
        int done = 0;
        const int total = files.size();
        for (const QFileInfo &fi : files) {
            if (!MediaUtils::isSupportedImage(fi.fileName())
                && !MediaUtils::isSupportedVideo(fi.fileName()))
                continue;
            SyncTask up;
            up.id = QUuid::createUuid().toString();
            up.type = QStringLiteral("upload");
            up.albumId = albumId;
            up.albumName = albumName;
            up.fileName = fi.fileName();
            up.localPath = fi.absoluteFilePath();
            up.remotePath = remoteDir + QLatin1Char('/') + fi.fileName();
            up.status = QStringLiteral("PENDING");
            up.bytesTotal = fi.size();
            up.createdAt = QDateTime::currentDateTime();
            enqueue(up);
            emit albumProgress(albumName, ++done, total);
        }
        emit statusMessage(tr("正在同步：%1").arg(albumName));
    }, Qt::UniqueConnection);
}

void SyncManager::downloadAlbum(const QString &albumId, const QString &albumName,
                                const QString &localDir, const QString &remoteDir)
{
    if (!m_client)
        return;
    QDir().mkpath(localDir);
    m_client->propfind(remoteDir, 1);
    connect(m_client, &WebDAVClient::entriesListed, this,
            [this, albumId, albumName, localDir, remoteDir](const QString &path,
                    const QVariantList &entries, bool ok, const QString &) {
        if (path != remoteDir || !ok)
            return;
        int done = 0;
        const int total = entries.size();
        for (const QVariant &v : entries) {
            const QVariantMap e = v.toMap();
            if (e.value(QStringLiteral("isDir")).toBool())
                continue;
            const QString name = e.value(QStringLiteral("name")).toString();
            const qint64 size = e.value(QStringLiteral("size")).toLongLong();
            const QString localPath = localDir + QLatin1Char('/') + name;
            // 增量：本地已存在且大小一致则跳过
            if (QFileInfo::exists(localPath) && QFileInfo(localPath).size() == size)
                continue;
            SyncTask dl;
            dl.id = QUuid::createUuid().toString();
            dl.type = QStringLiteral("download");
            dl.albumId = albumId;
            dl.albumName = albumName;
            dl.fileName = name;
            dl.localPath = localPath;
            dl.remotePath = e.value(QStringLiteral("path")).toString();
            dl.status = QStringLiteral("PENDING");
            dl.bytesTotal = size;
            dl.createdAt = QDateTime::currentDateTime();
            enqueue(dl);
            emit albumProgress(albumName, ++done, total);
        }
    }, Qt::UniqueConnection);
}

void SyncManager::uploadFile(const QString &localPath, const QString &remotePath,
                             const QString &albumId, const QString &albumName)
{
    SyncTask t;
    t.id = QUuid::createUuid().toString();
    t.type = QStringLiteral("upload");
    t.albumId = albumId;
    t.albumName = albumName;
    t.fileName = QFileInfo(localPath).fileName();
    t.localPath = localPath;
    t.remotePath = remotePath;
    t.status = QStringLiteral("PENDING");
    t.bytesTotal = QFileInfo(localPath).size();
    t.createdAt = QDateTime::currentDateTime();
    enqueue(t);
}

void SyncManager::downloadFile(const QString &remotePath, const QString &localPath,
                               const QString &albumId, const QString &albumName)
{
    SyncTask t;
    t.id = QUuid::createUuid().toString();
    t.type = QStringLiteral("download");
    t.albumId = albumId;
    t.albumName = albumName;
    t.fileName = QFileInfo(localPath).fileName();
    t.localPath = localPath;
    t.remotePath = remotePath;
    t.status = QStringLiteral("PENDING");
    t.createdAt = QDateTime::currentDateTime();
    enqueue(t);
}

void SyncManager::deleteRemote(const QString &remotePath)
{
    SyncTask t;
    t.id = QUuid::createUuid().toString();
    t.type = QStringLiteral("delete");
    t.remotePath = remotePath;
    t.status = QStringLiteral("PENDING");
    t.createdAt = QDateTime::currentDateTime();
    enqueue(t);
}

void SyncManager::moveRemote(const QString &from, const QString &to)
{
    SyncTask t;
    t.id = QUuid::createUuid().toString();
    t.type = QStringLiteral("move");
    t.localPath = from;      // 借用 localPath 存源路径（move 任务的语义：from -> remotePath）
    t.remotePath = to;
    t.status = QStringLiteral("PENDING");
    t.createdAt = QDateTime::currentDateTime();
    enqueue(t);
}

void SyncManager::pause()
{
    m_paused = true;
    emit statusMessage(tr("同步已暂停"));
}

void SyncManager::resume()
{
    m_paused = false;
    emit statusMessage(tr("同步继续"));
    pump();
}

void SyncManager::cancelAll()
{
    m_client->cancelTransfers();
    m_queue.clear();
    m_running.clear();
    m_tasks.clear();
    QSqlQuery q(DatabaseManager::instance().database());
    q.exec(QStringLiteral("DELETE FROM SyncTasks WHERE status IN ('PENDING','RUNNING','PAUSED')"));
    emit tasksChanged();
    emit statusMessage(tr("同步任务已取消"));
}

void SyncManager::retryFailed()
{
    for (auto it = m_tasks.begin(); it != m_tasks.end(); ++it) {
        SyncTask &t = it.value();
        if (t.status == QLatin1String("FAILED")) {
            t.status = QStringLiteral("PENDING");
            t.retryCount = 0;
            t.errorMessage.clear();
            persist(t);
            m_queue.enqueue(t.id);
        }
    }
    emit tasksChanged();
    pump();
}

QVariantList SyncManager::taskList() const
{
    QVariantList out;
    for (const SyncTask &t : m_tasks) {
        QVariantMap m;
        m[QStringLiteral("id")] = t.id;
        m[QStringLiteral("type")] = t.type;
        m[QStringLiteral("albumName")] = t.albumName;
        m[QStringLiteral("fileName")] = t.fileName;
        m[QStringLiteral("status")] = t.status;
        m[QStringLiteral("bytesDone")] = t.bytesDone;
        m[QStringLiteral("bytesTotal")] = t.bytesTotal;
        m[QStringLiteral("errorMessage")] = t.errorMessage;
        out.append(m);
    }
    return out;
}

int SyncManager::runningCount() const
{
    return m_running.size();
}

int SyncManager::pendingCount() const
{
    return m_queue.size();
}

int SyncManager::failedCount() const
{
    int n = 0;
    for (const SyncTask &t : m_tasks)
        if (t.status == QLatin1String("FAILED"))
            ++n;
    return n;
}
