#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QIcon>

#include "AppContext.h"
#include "ThemeProvider.h"
#include "IconProvider.h"
#include "IPlatformService.h"

#ifdef Q_OS_ANDROID
#include "android/AndroidPlatformService.h"
#elif defined(Q_OS_WIN)
#include "windows/WindowsPlatformService.h"
#else
#include "linux/LinuxPlatformService.h"
#endif

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("FenSu Cloud Album"));
    app.setApplicationVersion(QStringLiteral("0.1.0"));
    app.setOrganizationName(QStringLiteral("FenSu"));
    app.setOrganizationDomain(QStringLiteral("fensu.cloud"));

    // 平台服务
#ifdef Q_OS_ANDROID
    AndroidPlatformService platform;
#elif defined(Q_OS_WIN)
    WindowsPlatformService platform;
#else
    LinuxPlatformService platform;
#endif

    // 应用上下文（QML 桥接）
    AppContext context;
    context.setPlatformService(&platform);
    context.initialize();

    // C++ 单例（替代 QML pragma Singleton，规避 Qt 6.4 qmlcachegen 缺陷）
    ThemeProvider themeProvider;
    IconProvider iconProvider(&themeProvider);

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("App"), &context);
    qmlRegisterSingletonInstance("FenSuCloudAlbum", 1, 0, "Theme", &themeProvider);
    qmlRegisterSingletonInstance("FenSuCloudAlbum", 1, 0, "Icons", &iconProvider);

    // 主题初始化：从设置恢复深色模式
    themeProvider.setDark(context.isDarkTheme());
    QObject::connect(&context, &AppContext::darkThemeChanged, &themeProvider,
                     [&themeProvider, &context]() {
        themeProvider.setDark(context.isDarkTheme());
    });

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, []() { QCoreApplication::exit(-1); },
                     Qt::QueuedConnection);

    // Qt 6.5+ 资源路径为 /qt/qml/<URI>，6.4 为 /<URI>
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    engine.loadFromModule(QStringLiteral("FenSuCloudAlbum"), QStringLiteral("Main"));
#else
    engine.load(QUrl(QStringLiteral("qrc:/FenSuCloudAlbum/qml/main.qml")));
#endif

    return app.exec();
}
