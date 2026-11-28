#pragma once

#include <QString>
#include <QDateTime>
#include <QList>

// 相册 = WebDAV Photos/ 下的一级文件夹
struct Album {
    QString id;
    QString name;
    QString remotePath;     // 例如 "Photos/动漫"
    QString localPath;      // 本地 AppData/Photos/动漫
    QString coverMediaId;
    int mediaCount = 0;
    int sortOrder = 0;
    QDateTime createdAt;
    QDateTime updatedAt;
};
