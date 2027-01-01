// SPDX-License-Identifier: GPL-3.0-only
#include "SnowSession.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QHash>
#include <QRegularExpression>
#include <QSaveFile>

#include "java/JavaVersion.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"
#include "modplatform/packwiz/Packwiz.h"

namespace {
// Bound to the catalog identity and the provider checksum, independent of the
// instance. A copied .index alone must never authorize a new download.
QString receipt(const Packwiz::V1::Mod& mod)
{
    const auto key = QStringList{ ModPlatform::ProviderCapabilities::name(mod.provider), mod.projectId.toString(), mod.fileId.toString(),
                                  mod.hashFormat.toLower(), mod.hash.toLower() }
                         .join('\n');
    return "snowac/catalog/" + QString::fromLatin1(QCryptographicHash::hash(key.toUtf8(), QCryptographicHash::Sha256).toHex());
}

bool validIdentity(const Packwiz::V1::Mod& mod)
{
    using Provider = ModPlatform::ResourceProvider;
    static const QRegularExpression id(R"(\A[A-Za-z0-9_-]+\z)");
    static const QRegularExpression hex(R"(\A[0-9a-fA-F]+\z)");
    const auto format = mod.hashFormat.toLower();
    const int digits = format == "sha512" ? 128 : format == "sha256" ? 64 : format == "sha1" ? 40 : 0;
    return (mod.provider == Provider::MODRINTH || mod.provider == Provider::FLAME) && mod.isValid() &&
           id.match(mod.projectId.toString()).hasMatch() && id.match(mod.fileId.toString()).hasMatch() && mod.hash.size() == digits &&
           hex.match(mod.hash).hasMatch();
}

bool hasReceipt(const Packwiz::V1::Mod& mod)
{
    QFile file(receipt(mod));
    const QFileInfo info(file);
    return info.isFile() && !info.isSymLink() && file.open(QIODevice::ReadOnly) && file.read(2) == "1";
}
}  // namespace

#ifdef Q_OS_LINUX
void SnowSession::applyProcessorCount(QStringList& args, const JavaVersion& java, int processors, int available)
{
    // Zero preserves the JVM defaults and any explicit advanced argument.
    if (processors <= 0 || !(java.major() >= 10 || (java.major() == 8 && java.security() >= 191)))
        return;
    args.removeIf([](const QString& arg) { return arg.startsWith("-XX:ActiveProcessorCount="); });
    args << QString("-XX:ActiveProcessorCount=%1").arg(qBound(1, processors, qMax(1, available)));
}

// Only follow the supervisor's Bubblewrap children. Never accept a PID from
// the game's logs or an instance file. The namespace-local PID is different.
qint64 SnowSession::javaProcess(qint64 supervisor)
{
    if (supervisor <= 0)
        return 0;
    auto parent = supervisor;
    for (int level = 0; level < 4; ++level) {
        QFile children(QString("/proc/%1/task/%1/children").arg(parent));
        if (!children.open(QIODevice::ReadOnly))
            return 0;
        qint64 next = 0;
        for (const auto& child : children.readAll().split(' ')) {
            const auto pid = child.toLongLong();
            if (pid <= 0)
                continue;
            const auto exe = QFile::symLinkTarget(QString("/proc/%1/exe").arg(pid));
            if (level > 0 && exe == "/lab/launcher")
                return pid;
            if (exe == "/usr/bin/bwrap")
                next = pid;
        }
        if (!next)
            return 0;
        parent = next;
    }
    return 0;
}
#endif

bool SnowSession::catalogUrl(ModPlatform::ResourceProvider provider, const QUrl& url)
{
    if (!url.isValid() || url.scheme() != "https" || !url.userInfo().isEmpty() || url.port(443) != 443)
        return false;
    const auto host = url.host();
    if (provider == ModPlatform::ResourceProvider::MODRINTH)
        return host == "cdn.modrinth.com" || host == "cdn-raw.modrinth.com";
    return provider == ModPlatform::ResourceProvider::FLAME &&
           (host.endsWith(".forgecdn.net") || host == "www.curseforge.com" || host == "curseforge.com");
}

bool SnowSession::catalogDownload(const Packwiz::V1::Mod& mod, const QUrl& url)
{
    return validIdentity(mod) && catalogUrl(mod.provider, url) && mod.filename.endsWith(".jar", Qt::CaseInsensitive) &&
           QFileInfo(mod.filename).fileName() == mod.filename;
}

bool SnowSession::recordDownload(const Packwiz::V1::Mod& mod, const QUrl& url)
{
    if (!catalogDownload(mod, url) || !QDir().mkpath("snowac/catalog"))
        return false;
    QSaveFile file(receipt(mod));
    return file.open(QIODevice::WriteOnly) && file.write("1") == 1 && file.commit();
}

QString SnowSession::inventory(const QDir& folder, QStringList& arguments)
{
    using Hash = QCryptographicHash;
    if (QFileInfo(folder.absolutePath()).isSymLink() || QFileInfo(folder.filePath(".index")).isSymLink())
        return "SnowAC · Diretório de mods redirecionado.";

    const QDir index(folder.filePath(".index"));
    QHash<QString, Packwiz::V1::Mod> catalog;
    for (const auto& file : index.entryInfoList({ "*.pw.toml" }, QDir::Files | QDir::NoSymLinks)) {
        const auto mod = Packwiz::V1::getIndexForMod(index, file.fileName());
        if (validIdentity(mod))
            catalog.insert(mod.filename, mod);
    }

    for (const auto& file : folder.entryInfoList({ "*.jar" }, QDir::Files | QDir::Hidden)) {
        const auto name = file.fileName();
        const auto it = catalog.constFind(name);
        if (file.isSymLink() || it == catalog.cend())
            return QString("SnowAC · Instale %1 pelo Modrinth ou CurseForge no Prism, ou desative o arquivo.").arg(name);
        const auto& mod = it.value();
        if (!hasReceipt(mod))
            return QString("SnowAC · Reinstale %1 pelo catálogo desta instalação.").arg(name);
        const auto format = mod.hashFormat.toLower();
        Hash provider(format == "sha512" ? Hash::Sha512 : format == "sha256" ? Hash::Sha256 : Hash::Sha1);
        Hash snapshot(Hash::Sha256);
        QFile jar(file.absoluteFilePath());
        if (!jar.open(QIODevice::ReadOnly))
            return jar.errorString();
        while (!jar.atEnd()) {
            const auto chunk = jar.read(256 * 1024);
            if (chunk.isEmpty())
                return QString("SnowAC · Erro ao ler %1.").arg(name);
            provider.addData(chunk);
            snapshot.addData(chunk);
        }
        if (provider.result().toHex() != mod.hash.toLower().toLatin1())
            return QString("SnowAC · %1 foi alterado. Reinstale pelo catálogo.").arg(name);
        arguments << folder.dirName() + "/" + name << QString::fromLatin1(snapshot.result().toHex());
    }
    return {};
}

QString SnowSession::prepare(MinecraftInstance& instance, const QString& java, QStringList& arguments)
{
    if (!instance.getPreLoadCommand().isEmpty() || !instance.getPreLaunchCommand().isEmpty() || !instance.getPostExitCommand().isEmpty())
        return "SnowAC · Desative os comandos personalizados de preparação, inicialização e saída.";
    if (!instance.getWrapperCommand().trimmed().isEmpty())
        return "SnowAC · Desative o comando de encapsulamento da instância.";
    if (!instance.getPackProfile()->getProfile()->getJarMods().isEmpty())
        return "SnowAC · Use o catálogo de mods em vez de modificar o JAR do jogo.";
    const auto settings = instance.settings();
    const auto geometry =
        settings->get("LaunchMaximized").toBool()
            ? QString("fullscreen")
            : QString("%1x%2").arg(settings->get("MinecraftWinWidth").toInt()).arg(settings->get("MinecraftWinHeight").toInt());
    arguments << "--prism-jni" << java << QDir("assets").absolutePath() << instance.librariesPath().absolutePath() << geometry;
    const auto nativeJars = instance.getNativeJars();
    arguments << QString::number(nativeJars.size()) << nativeJars;
    for (const auto& folder : { "mods", "coremods", "nilmods" }) {
        const auto error = inventory(QDir(QDir(instance.gameRoot()).filePath(folder)), arguments);
        if (!error.isEmpty())
            return error;
    }
    arguments << "--";
    return {};
}
