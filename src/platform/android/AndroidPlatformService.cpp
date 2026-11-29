#include "AndroidPlatformService.h"

#include <QJniObject>
#include <QJniEnvironment>
#include <QCoreApplication>
#include <QDebug>

// 通过 JNI 调用 com.fensu.album.PlatformBridge（Java 平台层）

static QJniObject bridge()
{
    // Qt 6.7: context() 返回 QtJniTypes::Context 包装，需 .object() 取 jobject
    return QJniObject("com/fensu/album/PlatformBridge",
                      "(Landroid/content/Context;)V",
                      QNativeInterface::QAndroidApplication::context().object());
}

// 单 String 参数、无返回值
static void jniVoid1(const char *method, const QString &arg1)
{
    const QJniObject b = bridge();
    if (!b.isValid())
        return;
    b.callMethod<void>(method,
                       "(Ljava/lang/String;)V",
                       QJniObject::fromString(arg1).object<jstring>());
}

// 无参数、无返回值
static void jniVoid0(const char *method)
{
    const QJniObject b = bridge();
    if (!b.isValid())
        return;
    b.callMethod<void>(method, "()V");
}

// 双 String 参数、无返回值
static void jniVoid2(const char *method, const QString &arg1, const QString &arg2)
{
    const QJniObject b = bridge();
    if (!b.isValid())
        return;
    b.callMethod<void>(method,
                       "(Ljava/lang/String;Ljava/lang/String;)V",
                       QJniObject::fromString(arg1).object<jstring>(),
                       QJniObject::fromString(arg2).object<jstring>());
}

static QString jniLoadSecret(const QString &key)
{
    const QJniObject b = bridge();
    if (!b.isValid()) {
        qWarning() << "PlatformBridge unavailable";
        return {};
    }
    const QJniObject result = b.callObjectMethod(
        "loadSecret",
        "(Ljava/lang/String;)[B",
        QJniObject::fromString(key).object<jstring>());
    if (!result.isValid())
        return {};
    const jbyteArray arr = result.object<jbyteArray>();
    QJniEnvironment env;
    const int len = env->GetArrayLength(arr);
    QByteArray bytes(len, Qt::Uninitialized);
    env->GetByteArrayRegion(arr, 0, len, reinterpret_cast<jbyte *>(bytes.data()));
    return QString::fromLatin1(bytes.toBase64());
}

bool AndroidPlatformService::saveSecret(const QString &key, const QByteArray &value)
{
    jniVoid2("saveSecret", key, QString::fromLatin1(value.toBase64()));
    return true;   // 平台层异常会在 Java 侧记录
}

QByteArray AndroidPlatformService::loadSecret(const QString &key)
{
    const QString b64 = jniLoadSecret(key);
    if (b64.isEmpty())
        return {};
    return QByteArray::fromBase64(b64.toLatin1());
}

bool AndroidPlatformService::deleteSecret(const QString &key)
{
    jniVoid1("deleteSecret", key);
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
    jniVoid1("shareFile", path);
}

void AndroidPlatformService::openInGallery(const QString &path)
{
    jniVoid1("openInGallery", path);
}

void AndroidPlatformService::notify(const QString &title, const QString &message)
{
    jniVoid2("notify", title, message);
}

bool AndroidPlatformService::scheduleBackupJob()
{
    jniVoid0("scheduleBackupJob");
    return true;
}
