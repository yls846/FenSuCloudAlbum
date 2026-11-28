#include <QtTest>
#include <QCoreApplication>

#include "Media/Media.h"

class TestMedia : public QObject
{
    Q_OBJECT
private slots:
    void testMediaTypeFromMime();
    void testSupportedExtensions();
    void testFormatBytes();
    void testFormatDuration();
    void testFriendlyDate();
};

void TestMedia::testMediaTypeFromMime()
{
    QCOMPARE(MediaUtils::mediaTypeFromMime("image/jpeg"), QStringLiteral("photo"));
    QCOMPARE(MediaUtils::mediaTypeFromMime("video/mp4"), QStringLiteral("video"));
    QCOMPARE(MediaUtils::mediaTypeFromMime("text/plain"), QStringLiteral("unknown"));
}

void TestMedia::testSupportedExtensions()
{
    QVERIFY(MediaUtils::isSupportedImage("001.jpg"));
    QVERIFY(MediaUtils::isSupportedImage("002.HEIC"));
    QVERIFY(!MediaUtils::isSupportedImage("note.txt"));
    QVERIFY(MediaUtils::isSupportedVideo("003.mp4"));
    QVERIFY(MediaUtils::isSupportedVideo("004.mkv"));
    QVERIFY(!MediaUtils::isSupportedVideo("004.mp3"));
}

void TestMedia::testFormatBytes()
{
    QCOMPARE(MediaUtils::formatBytes(512), QStringLiteral("512 B"));
    QCOMPARE(MediaUtils::formatBytes(2048), QStringLiteral("2.0 KB"));
    // 5GB 显示
    const QString gb = MediaUtils::formatBytes(qint64(5) * 1024 * 1024 * 1024);
    QVERIFY(gb.startsWith("5.0"));
}

void TestMedia::testFormatDuration()
{
    QCOMPARE(MediaUtils::formatDuration(0), QStringLiteral("0:00"));
    QCOMPARE(MediaUtils::formatDuration(65), QStringLiteral("1:05"));
    QCOMPARE(MediaUtils::formatDuration(3661), QStringLiteral("1:01:01"));
}

void TestMedia::testFriendlyDate()
{
    const QDateTime today = QDateTime::currentDateTime();
    QCOMPARE(MediaUtils::friendlyDate(today), QStringLiteral("今天"));
    QCOMPARE(MediaUtils::friendlyDate(today.addDays(-1)), QStringLiteral("昨天"));
    const QDateTime old = QDateTime(QDate(2026, 9, 19), QTime(10, 0));
    const QString label = MediaUtils::friendlyDate(old);
    QVERIFY(label.contains("2026"));
    QVERIFY(label.contains("9"));
}

QTEST_GUILESS_MAIN(TestMedia)
#include "tst_media.moc"
