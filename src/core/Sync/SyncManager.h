#pragma once

#include <QObject>
#include <QString>
#include <QHash>
#include <QQueue>
#include <QSet>
#include <QTimer>
#include <QDateTime>
#include <QVariantList>

class WebDAVClient;
class DatabaseManager;

// 同步任务：文件夹是逻辑同步单元，文件是实际传输单元
struct SyncTask {
    QString id;
    QString type;               // mkcol | upload | download | delete | move | metadata
    QString albumId;
    QString albumName;
    QString fileName;
    QString localPath;
    QString remotePath;
    QString status;             // PENDING | RUNNING | PAUSED | DONE | FAILED | CANCELED
    qint64 bytesDone = 0;
    qint64 bytesTotal = 0;
    int retryCount = 0;
    QString errorMessage;
    QDateTime createdAt;
};

class SyncManager : public QObject
{
    Q_OBJECT
public:
    explicit SyncManager(QObject *parent = nullptr);

    void setWebDAVClient(WebDAVClient *client);
    void initialize();          // 从数据库恢复未完成任务

    // 文件夹级同步
    Q_INVOKABLE void syncAlbum(const QString &albumId, const QString &albumName,
                               const QString &localDir, const QString &remoteDir);
    Q_INVOKABLE void downloadAlbum(const QString &albumId, const QString &albumName,
                                   const QString &localDir, const QString &remoteDir);
    // 单文件
    Q_INVOKABLE void uploadFile(const QString &localPath, const QString &remotePath,
                                const QString &albumId = QString(), const QString &albumName = QString());
    Q_INVOKABLE void downloadFile(const QString &remotePath, const QString &localPath,
                                  const QString &albumId = QString(), const QString &albumName = QString());
    Q_INVOKABLE void deleteRemote(const QString &remotePath);
    Q_INVOKABLE void moveRemote(const QString &from, const QString &to);

    Q_INVOKABLE void pause();
    Q_INVOKABLE void resume();
    Q_INVOKABLE void cancelAll();
    Q_INVOKABLE void retryFailed();

    Q_INVOKABLE QVariantList taskList() const;
    Q_INVOKABLE int runningCount() const;
    Q_INVOKABLE int pendingCount() const;
    Q_INVOKABLE int failedCount() const;

signals:
    void tasksChanged();
    void progressChanged(int done, int total, int currentIndex, int totalTasks);
    void albumProgress(const QString &albumName, int done, int total);
    void statusMessage(const QString &message);
    void transferComplete(const QString &operation, const QString &remotePath, bool ok);

private:
    void enqueue(const SyncTask &t);
    void persist(const SyncTask &t);
    void pump();                // 调度下一个任务
    void startTask(const QString &taskId);
    void finishTask(const QString &taskId, bool ok, const QString &error);
    void scheduleRetry(const QString &taskId);
    void markMediaStatus(const SyncTask &t, const QString &status);

    static constexpr int kMaxRetries = 5;
    static constexpr int kMaxConcurrent = 2;   // 并发传输上限

    WebDAVClient *m_client = nullptr;
    QHash<QString, SyncTask> m_tasks;          // id -> task
    QQueue<QString> m_queue;                   // 待执行
    QSet<QString> m_running;                   // 执行中
    QSet<QString> m_pausedSet;
    bool m_paused = false;
    QTimer m_retryTimer;
};
