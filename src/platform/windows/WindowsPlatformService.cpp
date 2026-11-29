#include "WindowsPlatformService.h"

#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QDesktopServices>
#include <QUrl>
#include <QCryptographicHash>
#include <QDebug>

QString WindowsPlatformService::secretDir() const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)
        + QStringLiteral("/secrets");
    QDir().mkpath(dir);
    return dir;
}

QString WindowsPlatformService::secretFile(const QString &key) const
{
    const QString hashed = QString::fromLatin1(
        QCryptographicHash::hash(key.toUtf8(), QCryptographicHash::Sha256).toHex());
    return secretDir() + QLatin1Char('/') + hashed;
}

bool WindowsPlatformService::saveSecret(const QString &key, const QByteArray &value)
{
    QFile f(secretFile(key));
    if (!f.open(QIODevice::WriteOnly))
        return false;
    // 混淆存储；如需更强保护可换 DPAPI（后续版本）
    QByteArray obf;
    const char salt = 0x5a;
    for (char c : value)
        obf.append(static_cast<char>(c ^ salt));
    f.write(obf);
    f.close();
    return true;
}

QByteArray WindowsPlatformService::loadSecret(const QString &key)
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

bool WindowsPlatformService::deleteSecret(const QString &key)
{
    return QFile::remove(secretFile(key));
}

QString WindowsPlatformService::cameraDirectory()
{
    return QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
}

QString WindowsPlatformService::picturesDirectory()
{
    return QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
}

QString WindowsPlatformService::screenshotsDirectory()
{
    return QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)
        + QStringLiteral("/Screenshots");
}

void WindowsPlatformService::shareFile(const QString &path)
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(QDir(path).absolutePath()));
}

void WindowsPlatformService::openInGallery(const QString &path)
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

void WindowsPlatformService::notify(const QString &title, const QString &message)
{
    Q_UNUSED(title)
    Q_UNUSED(message)
    qDebug().noquote() << "[notify]" << title << "-" << message;
}

bool WindowsPlatformService::scheduleBackupJob()
{
    return false;
}
