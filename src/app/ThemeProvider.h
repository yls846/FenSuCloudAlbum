#pragma once

#include <QObject>
#include <QColor>
#include <QString>

// 主题提供者（QML 单例 "Theme"）。
// 用 C++ 注册替代 QML pragma Singleton：避免 Qt 6.4 qmlcachegen
// 对 QML 单例的属性/函数处理缺陷，所有 Qt 版本行为一致。
class ThemeProvider : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool dark READ dark WRITE setDark NOTIFY darkChanged)
    Q_PROPERTY(QColor primary READ primary CONSTANT)
    Q_PROPERTY(QColor onPrimary READ onPrimary CONSTANT)
    Q_PROPERTY(QColor primaryContainer READ primaryContainer CONSTANT)
    Q_PROPERTY(QColor onPrimaryContainer READ onPrimaryContainer CONSTANT)
    Q_PROPERTY(QColor error READ error CONSTANT)
    Q_PROPERTY(QColor onError READ onError CONSTANT)
    Q_PROPERTY(QColor background READ background NOTIFY darkChanged)
    Q_PROPERTY(QColor onBackground READ onBackground NOTIFY darkChanged)
    Q_PROPERTY(QColor surface READ surface NOTIFY darkChanged)
    Q_PROPERTY(QColor onSurface READ onSurface NOTIFY darkChanged)
    Q_PROPERTY(QColor surfaceVariant READ surfaceVariant NOTIFY darkChanged)
    Q_PROPERTY(QColor onSurfaceVariant READ onSurfaceVariant NOTIFY darkChanged)
    Q_PROPERTY(QColor outline READ outline NOTIFY darkChanged)
    Q_PROPERTY(QColor divider READ divider NOTIFY darkChanged)
    Q_PROPERTY(QColor scrim READ scrim CONSTANT)
    Q_PROPERTY(QColor accent READ accent NOTIFY darkChanged)
    Q_PROPERTY(int spacingXs READ spacingXs CONSTANT)
    Q_PROPERTY(int spacingS READ spacingS CONSTANT)
    Q_PROPERTY(int spacingM READ spacingM CONSTANT)
    Q_PROPERTY(int spacingL READ spacingL CONSTANT)
    Q_PROPERTY(int radiusM READ radiusM CONSTANT)
    Q_PROPERTY(int radiusL READ radiusL CONSTANT)

public:
    explicit ThemeProvider(QObject *parent = nullptr);

    bool dark() const { return m_dark; }
    void setDark(bool d);

    QColor primary() const { return QColor(QStringLiteral("#6750A4")); }
    QColor onPrimary() const { return QColor(QStringLiteral("#FFFFFF")); }
    QColor primaryContainer() const { return QColor(QStringLiteral("#EADDFF")); }
    QColor onPrimaryContainer() const { return QColor(QStringLiteral("#21005D")); }
    QColor error() const { return QColor(QStringLiteral("#B3261E")); }
    QColor onError() const { return QColor(QStringLiteral("#FFFFFF")); }

    QColor background() const { return pick("#FFFBFE", "#1C1B1F"); }
    QColor onBackground() const { return pick("#1C1B1F", "#E6E1E5"); }
    QColor surface() const { return pick("#FFFFFF", "#1C1B1F"); }
    QColor onSurface() const { return pick("#1C1B1F", "#E6E1E5"); }
    QColor surfaceVariant() const { return pick("#E7E0EC", "#49454F"); }
    QColor onSurfaceVariant() const { return pick("#49454F", "#CAC4D0"); }
    QColor outline() const { return pick("#79747E", "#938F99"); }
    QColor divider() const { return pick("#E0E0E0", "#2D2D2D"); }
    QColor scrim() const { return QColor(QStringLiteral("#000000")); }
    QColor accent() const { return m_dark ? QColor(QStringLiteral("#D0BCFF")) : primary(); }

    int spacingXs() const { return 4; }
    int spacingS() const { return 8; }
    int spacingM() const { return 16; }
    int spacingL() const { return 24; }
    int radiusM() const { return 12; }
    int radiusL() const { return 16; }

signals:
    void darkChanged();

private:
    QColor pick(const char *light, const char *darkColor) const
    {
        return m_dark ? QColor(QLatin1String(darkColor)) : QColor(QLatin1String(light));
    }

    bool m_dark = false;
};
