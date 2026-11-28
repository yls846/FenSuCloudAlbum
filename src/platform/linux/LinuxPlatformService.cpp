#include "LinuxPlatformService.h"

#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QDesktopServices>
#include <QUrl>
#include <QCryptographicHash>
#include <QDebug>

QString LinuxPlatformService::secretDir() const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)
        + QStringLiteral("/secrets");
    QDir().mkpath(dir);
    return dir;
}

QString LinuxPlatformService::secretFile(const QString &key) const
{
    // 键名做哈希，避免明文语义出现在文件名
    const QString hashed = QString::fromLatin1(
        QCryptographicHash::hash(key.toUtf8(), QCryptographicHash::Sha256).toHex());
    return secretDir() + QLatin1Char('/') + hashed;
}

bool LinuxPlatformService::saveSecret(const QString &key, const QByteArray &value)
{
    QFile f(secretFile(key));
    if (!f.open(QIODevice::WriteOnly))
        return false;
    // 桌面环境没有 Keystore；用简单混淆，权限设为仅本用户可读
    QByteArray obf;
    const char salt = 0x5a;
    for (char c : value)
        obf.append(static_cast<char>(c ^ salt));
    f.write(obf);
    f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    f.close();
    return true;
}

QByteArray LinuxPlatformService::loadSecret(const QString &key)
{
    QFile f(secretFile(key));
    if (!f.open(QIODevice::ReadOnly))
        return {};
    QByteArray obf = f.readAll();
    f.close();
    QByteArray out;
    const char salt = 0x5a;
    for (char c : obf)
        out.append(static_cast<char>(c ^ salt));
    return out;
}

bool LinuxPlatformService::deleteSecret(const QString &key)
{
    return QFile::remove(secretFile(key));
}

QString LinuxPlatformService::cameraDirectory()
{
    return QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
}

QString LinuxPlatformService::picturesDirectory()
{
    return QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
}

QString LinuxPlatformService::screenshotsDirectory()
{
    return QDir::homePath() + QStringLiteral("/Pictures/Screenshots");
}

void LinuxPlatformService::shareFile(const QString &path)
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(QDir(path).absolutePath()));
}

void LinuxPlatformService::openInGallery(const QString &path)
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

void LinuxPlatformService::notify(const QString &title, const QString &message)
{
    Q_UNUSED(title)
    Q_UNUSED(message)
    qDebug().noquote() << "[notify]" << title << "-" << message;
}

bool LinuxPlatformService::scheduleBackupJob()
{
    return false;   // 桌面版暂不提供后台任务
}
