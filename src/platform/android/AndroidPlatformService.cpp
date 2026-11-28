#include "AndroidPlatformService.h"

#include <QJniObject>
#include <QCoreApplication>
#include <QStandardPaths>
#include <QDebug>

// 通过 JNI 调用 com.fensu.album.PlatformBridge（Kotlin/Java 层）
QString AndroidPlatformService::jniCall(const QString &method, const QString &arg1,
                                        const QString &arg2) const
{
    QJniObject bridge(QStringLiteral("com/fensu/album/PlatformBridge"),
                      QStringLiteral("(Landroid/content/Context;)V"),
                      QNativeInterface::QAndroidApplication::context());
    if (!bridge.isValid()) {
        qWarning() << "PlatformBridge unavailable";
        return {};
    }
    if (method == QLatin1String("loadSecret")) {
        QJniObject result = bridge.callObjectMethod(
            "loadSecret", "(Ljava/lang/String;)[B",
            QJniObject::fromString(arg1).object<jstring>());
        if (result.isValid()) {
            jbyteArray arr = result.object<jbyteArray>();
            QJniEnvironment env;
            const int len = env->GetArrayLength(arr);
            QByteArray bytes(len, Qt::Uninitialized);
            env->GetByteArrayRegion(arr, 0, len, reinterpret_cast<jbyte *>(bytes.data()));
            return QString::fromLatin1(bytes.toBase64());
        }
        return {};
    }
    bridge.callMethod<void>(method.toUtf8().constData(),
                            "(Ljava/lang/String;Ljava/lang/String;)V",
                            QJniObject::fromString(arg1).object<jstring>(),
                            QJniObject::fromString(arg2).object<jstring>());
    return {};
}

bool AndroidPlatformService::saveSecret(const QString &key, const QByteArray &value)
{
    jniCall(QStringLiteral("saveSecret"), key,
            QString::fromLatin1(value.toBase64()));
    return true;   // 平台层异常会在 Java 侧记录
}

QByteArray AndroidPlatformService::loadSecret(const QString &key)
{
    const QString b64 = jniCall(QStringLiteral("loadSecret"), key);
    if (b64.isEmpty())
        return {};
    return QByteArray::fromBase64(b64.toLatin1());
}

bool AndroidPlatformService::deleteSecret(const QString &key)
{
    jniCall(QStringLiteral("deleteSecret"), key);
    return true;
}

QString AndroidPlatformService::cameraDirectory()
{
    return QStringLiteral("/sdcard/DCIM/Camera");
}

QString AndroidPlatformService::picturesDirectory()
{
    return QStringLiteral("/sdcard/Pictures");
}

QString AndroidPlatformService::screenshotsDirectory()
{
    return QStringLiteral("/sdcard/Pictures/Screenshots");
}

void AndroidPlatformService::shareFile(const QString &path)
{
    jniCall(QStringLiteral("shareFile"), path);
}

void AndroidPlatformService::openInGallery(const QString &path)
{
    jniCall(QStringLiteral("openInGallery"), path);
}

void AndroidPlatformService::notify(const QString &title, const QString &message)
{
    jniCall(QStringLiteral("notify"), title, message);
}

bool AndroidPlatformService::scheduleBackupJob()
{
    jniCall(QStringLiteral("scheduleBackupJob"));
    return true;
}
