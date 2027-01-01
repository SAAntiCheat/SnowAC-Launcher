// SPDX-License-Identifier: GPL-3.0-only
#include "Controller.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QSaveFile>

Controller::Controller(const QString& root) : profile(root)
{
    process.setProcessChannelMode(QProcess::MergedChannels);
    auto env = QProcessEnvironment::systemEnvironment();
    for (auto key : { "CURSEFORGE_API_KEY", "SNOWAC_MS_CLIENT_ID", "SNOWAC_ELY_CLIENT_ID", "SNOWAC_ELY_SECRET" })
        env.remove(key);
    if (!env.contains("SNOWAC_JAVA_HOME") && *SNOWAC_DEFAULT_JDK)
        env.insert("SNOWAC_JAVA_HOME", SNOWAC_DEFAULT_JDK);
    if (!env.contains("SNOWAC_CACHE") && *SNOWAC_DEFAULT_CACHE)
        env.insert("SNOWAC_CACHE", SNOWAC_DEFAULT_CACHE);
    process.setProcessEnvironment(env);
    connect(&process, &QProcess::readyReadStandardOutput, this, &Controller::readOutput);
    connect(&process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            emit state("Não foi possível iniciar snowac-container. Recompile a base.", true);
    });
    connect(&process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus exit) {
        readOutput();
        if (exit != QProcess::NormalExit || code != 0) {
            emit state("Falha no Container. Consulte os logs.", true);
        } else
            emit state(checking ? "Verificação concluída." : "Sessão encerrada.");
    });
}

void Controller::readOutput()
{
    buffer += process.readAllStandardOutput();
    while (buffer.contains('\n')) {
        auto i = buffer.indexOf('\n');
        const QString line = QString::fromUtf8(buffer.left(i));
        buffer.remove(0, i + 1);
        emit log(line);
        if (stopping)
            continue;
        if (line.startsWith("[SnowAC] 70 JARs"))
            emit state("Validando o ambiente…");
        if (line.contains("Loading Minecraft 1.21.11 with Fabric Loader"))
            emit state("Carregando o Fabric…");
        if (line.contains("[Render thread/INFO]") && (line.contains("OpenGL Vendor") || line.contains("minecraft:textures/atlas/gui.png")))
            emit state("Minecraft em execução");
    }
    if (buffer.size() > 65536)
        buffer.clear();
}

void Controller::start(QString player, bool check)
{
    if (busy())
        return;
    if (!Profile::validName(player))
        return emit state("Use de 3 a 16 letras, números ou _.", true);
    if (const auto error = profile.validate(); !error.isEmpty())
        return emit state(error, true);
    buffer.clear();
    checking = check;
    stopping = false;
    QStringList args;
    if (check)
        args << "--check";
    else {
        if (instance.fullscreen)
            args << "--fullscreen";
        if (instance.graphics == "nvidia" || instance.graphics == "software")
            args << "--" + instance.graphics;
    }
    args << "--inventory" << "--memory=" + QString::number(instance.memory) << "--loader=" + instance.loader;
    args << "--profile" << player << profile.mods.absolutePath();
    process.start(QCoreApplication::applicationDirPath() + "/snowac-container", args);
    process.write(profile.inventory());
    emit state(check ? "Verificando arquivos…" : "Preparando o Container…");
}

void Controller::stop()
{
    if (!running() || stopping)
        return;
    stopping = true;
    process.closeWriteChannel();
    emit state("Encerrando…");
}

void Controller::exportProfile(const QString& path)
{
    if (busy() || path.isEmpty())
        return;
    if (auto error = profile.validate(); !error.isEmpty())
        return emit state(error, true);
    if (!path.endsWith(".json", Qt::CaseInsensitive) || QFileInfo(path).dir().canonicalPath() == profile.mods.canonicalPath())
        return emit state("Salve o JSON fora da pasta de mods.", true);
    QJsonArray mods;
    for (const auto& mod : profile.catalog) {
        mods.append(QJsonObject{ { "name", mod.title },
                                 { "provider", mod.provider },
                                 { "version", mod.version },
                                 { "sha256", QString::fromLatin1(mod.sha256.toHex()) },
                                 { "modrinthProject", mod.project },
                                 { mod.provider == "Modrinth" ? "modrinthVersion" : "curseforgeFile", mod.release },
                                 { "curseforgeProject", mod.curseId } });
    }
    const auto manifest =
        QJsonDocument(QJsonObject{ { "format", 1 }, { "minecraft", "1.21.11" }, { "fabric", instance.loader }, { "mods", mods } }).toJson();
    QSaveFile out(path);
    if (!out.open(QFile::WriteOnly) || out.write(manifest) != manifest.size() || !out.commit())
        return emit state("Falha ao salvar a lista.", true);
    emit state("Lista de mods exportada.");
}

void Controller::select(const QString& root, Instance selected)
{
    if (busy())
        return;
    ++generation;
    instance = selected;
    profile = Profile(root);
}
void Controller::remove(QString id)
{
    if (busy())
        return;
    auto error = profile.remove(id);
    emit state(error.isEmpty() ? "Mod removido da instância." : error, !error.isEmpty());
}
