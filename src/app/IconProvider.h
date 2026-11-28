#pragma once

#include <QObject>
#include <QString>

class ThemeProvider;

// 图标提供者（QML 单例 "Icons"）。
// 内联 SVG data URL（Material 风格几何图形，自绘路径）。
// C++ 注册避免 QML 单例函数在 qmlcachegen 下不可用的问题。
class IconProvider : public QObject
{
    Q_OBJECT
public:
    explicit IconProvider(ThemeProvider *theme, QObject *parent = nullptr);

    Q_INVOKABLE QString albums();
    Q_INVOKABLE QString photos();
    Q_INVOKABLE QString create();
    Q_INVOKABLE QString search();
    Q_INVOKABLE QString close();
    Q_INVOKABLE QString more();
    Q_INVOKABLE QString share();
    Q_INVOKABLE QString addAlbum();
    Q_INVOKABLE QString trash();
    Q_INVOKABLE QString archive();
    Q_INVOKABLE QString download();
    Q_INVOKABLE QString edit();
    Q_INVOKABLE QString calendar();
    Q_INVOKABLE QString info();
    Q_INVOKABLE QString back();
    Q_INVOKABLE QString play();
    Q_INVOKABLE QString video();
    Q_INVOKABLE QString check();
    Q_INVOKABLE QString settings();
    Q_INVOKABLE QString refresh();
    Q_INVOKABLE QString rotate();
    Q_INVOKABLE QString flip();
    Q_INVOKABLE QString crop();
    Q_INVOKABLE QString autoFix();
    Q_INVOKABLE QString filter();
    Q_INVOKABLE QString undo();
    Q_INVOKABLE QString emptyAlbum();
    Q_INVOKABLE QString cloud();
    Q_INVOKABLE QString cloudOff();
    Q_INVOKABLE QString cloudUpload();

private:
    QString svg(const QString &path, const QString &fillColor = QString()) const;

    ThemeProvider *m_theme = nullptr;
};
