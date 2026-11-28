#pragma once

#include <QString>

// 平台适配层接口：Android/Linux/Windows 各自实现。
// 通用业务逻辑只依赖此接口，不包含平台专属代码。
class PlatformService
{
public:
    virtual ~PlatformService() = default;

    // 安全存储凭据（Android: Keystore；桌面: 权限受限的本地文件）
    virtual bool saveSecret(const QString &key, const QByteArray &value) = 0;
    virtual QByteArray loadSecret(const QString &key) = 0;
    virtual bool deleteSecret(const QString &key) = 0;

    // 常用目录
    virtual QString cameraDirectory() = 0;
    virtual QString picturesDirectory() = 0;
    virtual QString screenshotsDirectory() = 0;

    // 打开系统分享
    virtual void shareFile(const QString &path) = 0;
    // 用系统相册应用打开
    virtual void openInGallery(const QString &path) = 0;

    // 通知（同步完成等）
    virtual void notify(const QString &title, const QString &message) = 0;

    // 后台任务支持（Android WorkManager 等）
    virtual bool scheduleBackupJob() = 0;
};
