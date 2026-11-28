#include <QtTest>
#include <QCoreApplication>
#include <QTemporaryDir>

#include "Database/DatabaseManager.h"
#include "Database/MediaRepository.h"
#include "Database/AlbumRepository.h"

class TestDatabase : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase();
    void testAlbumUpsert();
    void testMediaUpsertAndQuery();
    void testSearch();
    void cleanupTestCase();

private:
    QTemporaryDir m_dir;
};

void TestDatabase::initTestCase()
{
    QVERIFY(m_dir.isValid());
    QVERIFY(DatabaseManager::instance().initialize(
        m_dir.path() + QStringLiteral("/test.db")));
}

void TestDatabase::testAlbumUpsert()
{
    Album a;
    a.id = "album-1";
    a.name = "动漫";
    a.remotePath = "Photos/动漫";
    a.localPath = "/tmp/动漫";
    QVERIFY(AlbumRepository::upsert(a));

    const Album fetched = AlbumRepository::byId("album-1");
    QCOMPARE(fetched.name, QStringLiteral("动漫"));
    QCOMPARE(fetched.remotePath, QStringLiteral("Photos/动漫"));

    const QList<Album> all = AlbumRepository::all();
    QVERIFY(all.size() >= 1);
}

void TestDatabase::testMediaUpsertAndQuery()
{
    Media m;
    m.id = "media-1";
    m.albumId = "album-1";
    m.fileName = "001.jpg";
    m.localPath = "/tmp/001.jpg";
    m.remotePath = "Photos/动漫/001.jpg";
    m.mimeType = "image/jpeg";
    m.mediaType = "photo";
    m.fileSize = 12345;
    m.dateTaken = QDateTime(QDate(2026, 9, 19), QTime(12, 0));
    QVERIFY(MediaRepository::upsert(m));

    const Media fetched = MediaRepository::byId("media-1");
    QCOMPARE(fetched.fileName, QStringLiteral("001.jpg"));
    QCOMPARE(fetched.mediaType, QStringLiteral("photo"));
    QCOMPARE(fetched.fileSize, qint64(12345));

    const QList<Media> byAlbum = MediaRepository::byAlbum("album-1");
    QVERIFY(byAlbum.size() >= 1);

    QVERIFY(MediaRepository::setSyncStatus("media-1", "SYNCED"));
    QCOMPARE(MediaRepository::byId("media-1").syncStatus, QStringLiteral("SYNCED"));
}

void TestDatabase::testSearch()
{
    const QList<Media> hits = MediaRepository::search("001");
    QVERIFY(hits.size() >= 1);
}

void TestDatabase::cleanupTestCase()
{
    QSqlDatabase::database(DatabaseManager::instance().connectionName()).close();
}

QTEST_GUILESS_MAIN(TestDatabase)
#include "tst_database.moc"
