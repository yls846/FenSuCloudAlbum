#pragma once

#include "IPlatformService.h"
#include <QString>

// Linux 平台实现（开发调试用）。
class LinuxPlatformService : public PlatformService
{
public:
    bool saveSecret(const QString &key, const QByteArray &value) override;
    QByteArray loadSecret(const QString &key) override;
    bool deleteSecret(const QString &key) override;

    QString cameraDirectory() override;
    QString picturesDirectory() override;
    QString screenshotsDirectory() override;

    void shareFile(const QString &path) override;
    void openInGallery(const QString &path) override;
    void notify(const QString &title, const QString &message) override;
    bool scheduleBackupJob() override;

private:
    QString secretFile(const QString &key) const;
    QString secretDir() const;
};
