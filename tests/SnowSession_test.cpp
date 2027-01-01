// SPDX-License-Identifier: GPL-3.0-only
#include "minecraft/launch/SnowSession.h"
#include "java/JavaVersion.h"
#include <QCryptographicHash>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QTest>

class SnowSessionTest : public QObject {
    Q_OBJECT
   private slots:
#ifdef Q_OS_LINUX
    void processorOverrides()
    {
        const QStringList original{ "-Xmx2g", "-XX:ActiveProcessorCount=2" };
        auto args = original;
        SnowSession::applyProcessorCount(args, JavaVersion("21.0.4"), 0, 8);
        QCOMPARE(args, original);
        SnowSession::applyProcessorCount(args, JavaVersion("1.8.0_181"), 4, 8);
        QCOMPARE(args, original);
        SnowSession::applyProcessorCount(args, JavaVersion("1.8.0_191"), 4, 8);
        QCOMPARE(args, QStringList({ "-Xmx2g", "-XX:ActiveProcessorCount=4" }));
        SnowSession::applyProcessorCount(args, JavaVersion("21.0.4"), 12, 8);
        QCOMPARE(args, QStringList({ "-Xmx2g", "-XX:ActiveProcessorCount=8" }));
    }
#endif
    void catalogOnly_data()
    {
        QTest::addColumn<bool>("modrinth");
        QTest::newRow("Modrinth") << true;
        QTest::newRow("CurseForge") << false;
    }
    void catalogOnly()
    {
        QFETCH(bool, modrinth);
        const auto old = QDir::currentPath();
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QVERIFY(QDir::setCurrent(temp.path()));
        auto restore = qScopeGuard([&] { QDir::setCurrent(old); });
        QDir folder("example instance/mods");
        QVERIFY(folder.mkpath(".index"));
        QStringList arguments;
        using Hash = QCryptographicHash;
        using Provider = ModPlatform::ResourceProvider;
        const QByteArray content("example");
        Packwiz::V1::Mod mod{};
        mod.name = "Example";
        mod.slug = "example";
        mod.filename = "example + 1.0.jar";
        mod.provider = modrinth ? Provider::MODRINTH : Provider::FLAME;
        mod.projectId = 123;
        mod.fileId = 456;
        mod.hashFormat = modrinth ? "sha512" : "sha1";
        mod.hash = Hash::hash(content, modrinth ? Hash::Sha512 : Hash::Sha1).toHex();
        QFile file(folder.filePath(mod.filename));
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(content), content.size());
        file.close();
        QVERIFY(!SnowSession::inventory(folder, arguments).isEmpty());
        Packwiz::V1::updateModIndex(QDir(folder.filePath(".index")), mod);
        QVERIFY(!SnowSession::inventory(folder, arguments).isEmpty());
        const QUrl url(modrinth ? "https://cdn.modrinth.com/data/123/versions/456/example.jar"
                                : "https://edge.forgecdn.net/files/1/456/example.jar");
        QVERIFY(!SnowSession::recordDownload(mod, QUrl("file:///tmp/example.jar")));
        QVERIFY(!SnowSession::recordDownload(mod, QUrl("https://cdn.modrinth.com.invalid/example.jar")));
        QVERIFY(!SnowSession::recordDownload(mod, QUrl("http://edge.forgecdn.net/files/1/456/example.jar")));
        auto invalid = mod;
        invalid.hash = "invalid";
        QVERIFY(!SnowSession::recordDownload(invalid, url));
        invalid = mod;
        invalid.provider = modrinth ? Provider::FLAME : Provider::MODRINTH;
        QVERIFY(!SnowSession::recordDownload(invalid, url));
        QVERIFY(SnowSession::recordDownload(mod, url));
        QDir receipts("snowac/catalog");
        const auto paths = receipts.entryList(QDir::Files);
        QCOMPARE(paths.size(), 1);
        const auto receipt = receipts.absoluteFilePath(paths.first());
        QFile marker(receipt);
        QVERIFY(marker.open(QIODevice::WriteOnly));
        QCOMPARE(marker.write("10"), 2);
        marker.close();
        QVERIFY(!SnowSession::inventory(folder, arguments).isEmpty());
        QVERIFY(SnowSession::recordDownload(mod, url));
        QVERIFY(marker.rename(receipt + ".saved"));
        QVERIFY(marker.link(receipt));
        QVERIFY(!SnowSession::inventory(folder, arguments).isEmpty());
        QVERIFY(QFile::remove(receipt));
        QVERIFY(marker.rename(receipt));
        QCOMPARE(SnowSession::inventory(folder, arguments), QString());
        QCOMPARE(arguments, QStringList({ "mods/" + mod.filename, QString::fromLatin1(Hash::hash(content, Hash::Sha256).toHex()) }));
        QVERIFY(file.open(QIODevice::Append));
        file.write("changed");
        file.close();
        arguments.clear();
        QVERIFY(!SnowSession::inventory(folder, arguments).isEmpty());
        QVERIFY(file.rename(file.fileName() + ".disabled"));
        QVERIFY(SnowSession::inventory(folder, arguments).isEmpty());
        QVERIFY(arguments.isEmpty());
    }
};

QTEST_GUILESS_MAIN(SnowSessionTest)
#include "SnowSession_test.moc"
