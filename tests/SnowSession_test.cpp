// SPDX-License-Identifier: GPL-3.0-only
#include "minecraft/launch/SnowSession.h"
#include <QCryptographicHash>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include "java/JavaVersion.h"

#ifdef Q_OS_LINUX
#include "LoggedProcess.h"
#include "snowac/JavaPreflight.h"
#include "snowac/SupervisorStop.h"

namespace {
const QByteArray launchScript("#!/bin/sh\n[ \"$1\" = --prism-jni-verified-v1 ] && [ \"$2\" = 'java 21/bin/java' ] || exit 1\nexit 78\n");
const QByteArray validMetadata(R"({"java_version":"21.0.13.1","arch":"x86_64","vendor":"Eclipse Adoptium"})");
const QByteArray gracefulScript(R"(#!/bin/sh
trap 'echo stopped > stopped; exit 130' TERM
echo ready > ready
while :; do /usr/bin/sleep 0.02; done
)");

// Deliberately opaque contents. The UI must leave signature checks to the supervisor.
bool installFixture(const QDir& installation, const QByteArray& script = launchScript)
{
    if (!installation.mkpath("snowac-release/package/payload") || !installation.mkpath("snowac-release/state") ||
        !installation.mkpath("java 21/bin"))
        return false;
    for (const auto* path :
         { "snowac-release/package/manifest.json", "snowac-release/package/manifest.sig", "snowac-release/state/release-state.json" }) {
        QFile file(installation.filePath(path));
        if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly) || file.write("fixture") != 7)
            return false;
    }
    QFile java(installation.filePath("java 21/bin/java"));
    if (!java.open(QIODevice::WriteOnly | QIODevice::NewOnly) || !java.setPermissions(QFile::ReadOwner | QFile::ExeOwner))
        return false;
    java.close();
    QFile program(installation.filePath("snowac-container"));
    if (!program.open(QIODevice::WriteOnly | QIODevice::NewOnly) || program.write(script) != script.size())
        return false;
    program.close();
    return program.setPermissions(QFile::ReadOwner | QFile::ExeOwner);
}
}  // namespace
#endif

class SnowSessionTest : public QObject {
    Q_OBJECT
   private slots:
#ifdef Q_OS_LINUX
    void verifiedJava()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QDir installation(temp.filePath("example installation"));
        QByteArray script = R"(#!/bin/sh
[ "$#" = 2 ] && [ "$1" = --prism-preflight-v1 ] && [ "$2" = "$PWD/java 21/bin/java" ] || exit 1
[ "$LC_ALL" = C ] && [ "$PATH" = /usr/bin ] && [ -z "$HOME" ] || exit 2
printf 'diagnostic only\n' >&2
)";
        script += "printf '%s\\n' '" + validMetadata + "'\n";
        QVERIFY(installFixture(installation, script));
        const auto java = installation.filePath("java 21/bin/java");
        SnowSession::JavaPreflight preflight;
        QSignalSpy success(&preflight, &SnowSession::JavaPreflight::validated);
        QSignalSpy failure(&preflight, &SnowSession::JavaPreflight::failed);
        preflight.start(installation, java);
        QVERIFY(success.wait(5000));
        QCOMPARE(success.size(), 1);
        QCOMPARE(failure.size(), 0);
        QCOMPARE(success.first(), QVariantList({ java, "21.0.13.1", "x86_64", "Eclipse Adoptium" }));
        QCOMPARE(JavaVersion(success.first()[1].toString()).major(), 21);
    }

    void refusedJava_data()
    {
        QTest::addColumn<QByteArray>("script");
        const auto reply = [](const QByteArray& json) { return "#!/bin/sh\nprintf '%s\\n' '" + json + "'\n"; };
        QTest::newRow("supervisor refused") << reply(validMetadata) + "echo private >&2\nexit 78\n";
        QTest::newRow("failed start") << QByteArray("#!/missing/fixture/shell\n");
        QTest::newRow("missing metadata") << reply("{}");
        QTest::newRow("wrong version") << reply(QByteArray(validMetadata).replace("21.0.13.1", "17.0.5"));
        QTest::newRow("wrong architecture") << reply(QByteArray(validMetadata).replace("x86_64", "arm64"));
        QTest::newRow("wrong vendor") << reply(QByteArray(validMetadata).replace("Eclipse Adoptium", "private"));
        QTest::newRow("extra field") << reply(QByteArray(validMetadata).replace("}", R"(,"other":false})"));
        QTest::newRow("trailing data") << reply(validMetadata + "private");
        QTest::newRow("oversized reply") << reply(validMetadata + QByteArray(4096, ' '));
    }

    void refusedJava()
    {
        QFETCH(QByteArray, script);
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QDir installation(temp.filePath("example installation"));
        QVERIFY(installFixture(installation, script));
        SnowSession::JavaPreflight preflight;
        QSignalSpy success(&preflight, &SnowSession::JavaPreflight::validated);
        QSignalSpy failure(&preflight, &SnowSession::JavaPreflight::failed);
        preflight.start(installation, installation.filePath("java 21/bin/java"));
        QTRY_COMPARE_WITH_TIMEOUT(failure.size(), 1, 5000);
        QCOMPARE(success.size(), 0);
        const auto reason = failure.first().first().toString();
        QVERIFY(!reason.isEmpty());
        QVERIFY(!reason.contains("private"));
        QVERIFY(!reason.contains(temp.path()));
    }

    void unavailableJava()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QDir installation(temp.filePath("example installation"));
        QVERIFY(installFixture(installation));
        SnowSession::JavaPreflight preflight;
        QSignalSpy failure(&preflight, &SnowSession::JavaPreflight::failed);
        preflight.start(installation, installation.filePath("missing"));
        QCOMPARE(failure.size(), 1);
        const auto reason = failure.first().first().toString();
        QVERIFY(reason.contains("bin/java"));
        QVERIFY(reason.contains("Temurin 21.0.13.1+2"));
        QVERIFY(reason.contains("global"));
        QVERIFY(!reason.contains(temp.path()));
    }

    void javaDiagnostics_data()
    {
        QTest::addColumn<int>("code");
        QTest::addColumn<bool>("overridden");
        QTest::addColumn<QString>("expected");
        QTest::newRow("instance Java") << 65 << true << QStringLiteral("Editar → Configurações → Java");
        QTest::newRow("global Java") << 65 << false << QStringLiteral("usa o Java global");
        QTest::newRow("publication") << 78 << true << QStringLiteral("recusou a publicação");
        QTest::newRow("preparation") << 1 << true << QStringLiteral("/tmp");
        QTest::newRow("interrupted") << 130 << false << QStringLiteral("interrompida");
        QTest::newRow("unknown") << 42 << false << QStringLiteral("não concluiu");
    }

    void javaDiagnostics()
    {
        QFETCH(int, code);
        QFETCH(bool, overridden);
        QFETCH(QString, expected);
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QDir installation(temp.path());
        // Even valid-looking output is unusable when the check failed.
        const auto script = "#!/bin/sh\nprintf '%s\\n' '" + validMetadata + "'\necho private >&2\nexit " + QByteArray::number(code) + "\n";
        QVERIFY(installFixture(installation, script));
        SnowSession::JavaPreflight preflight;
        QSignalSpy success(&preflight, &SnowSession::JavaPreflight::validated);
        QSignalSpy failure(&preflight, &SnowSession::JavaPreflight::failed);
        using Source = SnowSession::JavaPreflight::Source;
        preflight.start(installation, installation.filePath("java 21/bin/java"), overridden ? Source::Instance : Source::Global);
        QVERIFY(failure.wait(5000));
        QCOMPARE(success.size(), 0);
        QCOMPARE(failure.size(), 1);
        const auto reason = failure.first().first().toString();
        QVERIFY2(reason.contains(expected), qPrintable(reason));
        QCOMPARE(reason.contains("bin/java do Temurin 21.0.13.1+2"), code == 65);
        QCOMPARE(reason.contains("Editar"), code == 65 && overridden);
        QCOMPARE(reason.contains("recusou a publicação"), code == 78);
        QVERIFY(!reason.contains("private"));
        QVERIFY(!reason.contains(temp.path()));
    }

    void interruptedJava()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QDir installation(temp.filePath("example installation"));
        QVERIFY(installFixture(installation, "#!/bin/sh\nexec /usr/bin/sleep 5\n"));
        const auto java = installation.filePath("java 21/bin/java");
        SnowSession::JavaPreflight preflight;
        QSignalSpy success(&preflight, &SnowSession::JavaPreflight::validated);
        QSignalSpy failure(&preflight, &SnowSession::JavaPreflight::failed);
        QSignalSpy cancelled(&preflight, &SnowSession::JavaPreflight::cancelled);
        preflight.start(installation, java, SnowSession::JavaPreflight::Source::Global, 25);
        QVERIFY(failure.wait(2000));
        QVERIFY(failure.first().first().toString().contains("expirou"));
        preflight.start(installation, java);
        preflight.cancel();
        QTRY_COMPARE_WITH_TIMEOUT(cancelled.size(), 1, 2000);
        QCOMPARE(success.size(), 0);
        QCOMPARE(failure.size(), 1);
    }

    void gracefulJavaCancellation()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QDir installation(temp.filePath("example installation"));
        QVERIFY(installFixture(installation, gracefulScript));
        SnowSession::JavaPreflight preflight;
        QSignalSpy success(&preflight, &SnowSession::JavaPreflight::validated);
        QSignalSpy failure(&preflight, &SnowSession::JavaPreflight::failed);
        QSignalSpy cancelled(&preflight, &SnowSession::JavaPreflight::cancelled);
        preflight.start(installation, installation.filePath("java 21/bin/java"));
        QTRY_VERIFY_WITH_TIMEOUT(installation.exists("ready"), 2000);
        preflight.cancel();
        preflight.cancel();
        QTRY_COMPARE_WITH_TIMEOUT(cancelled.size(), 1, 2000);
        QVERIFY(installation.exists("stopped"));
        QCOMPARE(success.size(), 0);
        QCOMPARE(failure.size(), 0);
    }

    void closingJavaStepPreservesShutdown()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QDir installation(temp.filePath("example installation"));
        QVERIFY(installFixture(installation, gracefulScript));
        {
            SnowSession::JavaPreflight preflight;
            preflight.start(installation, installation.filePath("java 21/bin/java"));
            QTRY_VERIFY_WITH_TIMEOUT(installation.exists("ready"), 2000);
            preflight.cancel();
        }
        QTRY_VERIFY_WITH_TIMEOUT(installation.exists("stopped"), 2000);
    }

    void gracefulSessionCancellation()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QDir installation(temp.filePath("example installation"));
        QVERIFY(installFixture(installation, gracefulScript));
        LoggedProcess process;
        process.setWorkingDirectory(installation.absolutePath());
        QVERIFY(SnowSession::configureSupervisor(process, installation, { "java 21/bin/java" }).isEmpty());
        bool cancelledOnExit = false;
        connect(&process, &LoggedProcess::stateChanged, this, [&](LoggedProcess::State state) {
            if (state == LoggedProcess::Finished)
                cancelledOnExit = SnowSession::SupervisorStop::requested(process);
        });
        process.start();
        QTRY_VERIFY_WITH_TIMEOUT(installation.exists("ready"), 2000);
        SnowSession::SupervisorStop::request(process);
        SnowSession::SupervisorStop::request(process);
        QTRY_COMPARE_WITH_TIMEOUT(process.state(), LoggedProcess::Finished, 2000);
        QCOMPARE(process.exitCode(), 130);
        QVERIFY(cancelledOnExit);
        QVERIFY(installation.exists("stopped"));
    }

    void supervisorShutdownDeadline()
    {
        using SnowSession::SupervisorStop;
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QDir installation(temp.filePath("example installation"));
        QVERIFY(installFixture(installation, gracefulScript));
        const auto program = installation.absoluteFilePath("snowac-container");
        QProcess reused;
        reused.setWorkingDirectory(installation.absolutePath());
        SupervisorStop::request(reused);
        QVERIFY(!SupervisorStop::requested(reused));
        reused.start(program);
        QTRY_VERIFY_WITH_TIMEOUT(installation.exists("ready"), 2000);
        SupervisorStop::request(reused);
        QTRY_COMPARE_WITH_TIMEOUT(reused.state(), QProcess::NotRunning, 2000);
        QCOMPARE(reused.exitStatus(), QProcess::NormalExit);
        QCOMPARE(reused.exitCode(), 130);
        QVERIFY(installation.exists("stopped"));

        // A later launch on the same QProcess must survive the first deadline.
        QVERIFY(QFile::remove(installation.filePath("ready")));
        reused.start(program);
        QTRY_VERIFY_WITH_TIMEOUT(installation.exists("ready"), 2000);
        QVERIFY(!SupervisorStop::requested(reused));
        const auto restartedPid = reused.processId();

        const QDir other(temp.filePath("other installation"));
        QVERIFY(installFixture(other, "#!/bin/sh\ntrap '' TERM\necho ready > ready\nexec /usr/bin/sleep 15\n"));
        LoggedProcess unresponsive;
        unresponsive.setWorkingDirectory(other.absolutePath());
        unresponsive.start(other.absoluteFilePath("snowac-container"));
        QTRY_VERIFY_WITH_TIMEOUT(other.exists("ready"), 2000);
        QElapsedTimer elapsed;
        elapsed.start();
        SupervisorStop::request(unresponsive);
        QVERIFY(elapsed.elapsed() < 1000);
        QVERIFY(SupervisorStop::requested(unresponsive));
        QCOMPARE(unresponsive.state(), LoggedProcess::Running);
        QTRY_COMPARE_WITH_TIMEOUT(unresponsive.state(), LoggedProcess::Aborted, 7500);
        QVERIFY(elapsed.elapsed() >= 5000);
        QCOMPARE(reused.state(), QProcess::Running);
        QCOMPARE(reused.processId(), restartedPid);
        SupervisorStop::request(reused);
        QTRY_COMPARE_WITH_TIMEOUT(reused.state(), QProcess::NotRunning, 2000);
        QCOMPARE(reused.exitCode(), 130);
    }

    void verifiedCommand()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QDir installation(temp.filePath("example installation"));
        QVERIFY(installFixture(installation));
        const QStringList parameters{ "java 21/bin/java",
                                      "assets",
                                      "library path",
                                      "854x480",
                                      "0",
                                      "--",
                                      "-Xms512m",
                                      "-Xmx4096m",
                                      "-cp",
                                      "NewLaunch.jar:game.jar",
                                      "org.prismlauncher.EntryPoint" };
        QProcess process;
        QVERIFY(SnowSession::configureSupervisor(process, installation, parameters).isEmpty());
        QCOMPARE(process.program(), installation.absoluteFilePath("snowac-container"));
        QCOMPARE(process.arguments(), QStringList{ "--prism-jni-verified-v1" } + parameters);
        process.start();
        QVERIFY(process.waitForStarted());
        QVERIFY(process.waitForFinished(5000));
        QCOMPARE(process.exitStatus(), QProcess::NormalExit);
        QCOMPARE(process.exitCode(), 78);
        const auto message = SnowSession::publicationFailure(process.exitCode());
        QVERIFY(message.contains("abertura"));
        QVERIFY(message.contains("durante a sessão"));
        QVERIFY(message.contains("repare"));
        QVERIFY(SnowSession::publicationFailure(0).isEmpty());
        QVERIFY(SnowSession::publicationFailure(1).isEmpty());
    }

    void incompleteOrRedirectedInstallation_data()
    {
        QTest::addColumn<QString>("path");
        for (const auto* path : { "snowac-container", "snowac-release", "snowac-release/package", "snowac-release/package/payload",
                                  "snowac-release/package/manifest.json", "snowac-release/package/manifest.sig", "snowac-release/state",
                                  "snowac-release/state/release-state.json" })
            QTest::newRow(path) << QString::fromLatin1(path);
    }

    void incompleteOrRedirectedInstallation()
    {
        QFETCH(QString, path);
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QDir installation(temp.filePath("example installation"));
        QVERIFY(installFixture(installation));
        QProcess process;
        const QStringList parameters{ "local option" };
        QVERIFY(SnowSession::configureSupervisor(process, installation, parameters).isEmpty());

        const auto original = installation.absoluteFilePath(path);
        const auto relocated = temp.filePath("relocated");
        QVERIFY(QDir().rename(original, relocated));
        const auto missing = SnowSession::configureSupervisor(process, installation, parameters);
        QVERIFY(missing.contains("Repare"));
        QVERIFY(!missing.contains(temp.path()));
        QVERIFY(!missing.contains(parameters.first()));
        QVERIFY(process.program().isEmpty());
        QVERIFY(process.arguments().isEmpty());
        QVERIFY(!QFileInfo::exists(original));

        QVERIFY(QFile::link(relocated, original));
        QVERIFY(QFileInfo::exists(original));
        const auto redirected = SnowSession::configureSupervisor(process, installation, parameters);
        QVERIFY(redirected.contains("Repare"));
        QVERIFY(!redirected.contains(temp.path()));
        QVERIFY(process.program().isEmpty());
        QVERIFY(process.arguments().isEmpty());
        QCOMPARE(process.state(), QProcess::NotRunning);
    }

    void unavailableSupervisor()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QDir installation(temp.filePath("app"));
        QVERIFY(installFixture(installation));
        QVERIFY(SnowSession::installationError(installation).isEmpty());
        QVERIFY(QFile::link(installation.absolutePath(), temp.filePath("redirected")));
        QVERIFY(!SnowSession::installationError(QDir(temp.filePath("redirected"))).isEmpty());
        QVERIFY(QFile::setPermissions(installation.filePath("snowac-container"), QFile::ReadOwner));
        QVERIFY(!SnowSession::installationError(installation).isEmpty());
    }

    void memorySummaryKeepsOnlyHeapSizes()
    {
        const QStringList args{ "-Dexample=private", "-Xms512m", "-Xmx4096m", "-cp", "private path", "-Xmx512m extra" };
        QCOMPARE(SnowSession::memorySummary(args), QString("-Xms512m -Xmx4096m"));
        QVERIFY(SnowSession::memorySummary({ "-Dexample=-Xms16m", "example.jar" }).isEmpty());
    }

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
