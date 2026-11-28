#pragma once

#include "IPlatformService.h"
#include <QString>

// Android 平台实现。
// 凭据存储在 Android Keystore；通过 JNI 调用 Kotlin/Java 平台层。
// 注意：此文件仅在 Android 构建时编译，通过 CMake 平台区分。
class AndroidPlatformService : public PlatformService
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
    QString jniCall(const QString &method, const QString &arg1 = QString(),
                    const QString &arg2 = QString()) const;
};
