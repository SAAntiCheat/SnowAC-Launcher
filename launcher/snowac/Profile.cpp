// SPDX-License-Identifier: GPL-3.0-only
#include "Profile.h"
#include <QCryptographicHash>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QSettings>
#include <algorithm>

namespace {
// Keep download receipts outside the instance. They protect against a replaced instance,
// not against a compromised host or edits to the launcher's own configuration.
QString receipt(const Mod& m)
{
    const auto project = m.provider == "CurseForge" ? m.curseId : m.project;
    return m.provider + ":" + project + ":" + m.release;
}
bool knownDownload(const Mod& m, const QSettings& receipts)
{
    const auto key = QString::fromLatin1(m.sha256.toHex());
    if (receipts.value(m.provider + "/" + key).toString() == receipt(m))
        return true;
    // Only the original catalog can predate receipts.
    QFile pins(":/catalog.tsv");
    if (!pins.open(QFile::ReadOnly))
        return false;
    while (!pins.atEnd()) {
        const auto row = QString::fromUtf8(pins.readLine()).trimmed().split('\t');
        if (row.size() == 7 && row[0] == m.id && row[3] == m.project && row[4] == m.release && row[5] == m.curseId && row[6] == key)
            return true;
    }
    return false;
}
}  // namespace

Profile::Profile(const QString& root) : mods(QDir(root).absoluteFilePath("mods")), registry(QDir(root).absoluteFilePath("downloads.ini"))
{
    mods.mkpath(".");
    reload();
}

bool Profile::validName(const QString& text)
{
    static const QRegularExpression re(R"(\A[A-Za-z0-9_]{3,16}\z)");
    return re.match(text).hasMatch();
}

QString Profile::matching(const QString& project, bool curse) const
{
    for (const auto& mod : catalog)
        if ((curse ? mod.curseId : mod.project) == project)
            return mod.id;
    return {};
}

void Profile::reload()
{
    catalog.clear();
    if (QFileInfo(mods.path()).isSymLink() || QFileInfo(registry).isSymLink())
        return;
    QSettings db(registry, QSettings::IniFormat);
    // Migrate the original four pinned downloads only when both the record and file exist.
    QFile pins(":/catalog.tsv");
    if (!pins.open(QFile::ReadOnly))
        qFatal("Catálogo ausente");
    while (!pins.atEnd()) {
        auto row = QString::fromUtf8(pins.readLine()).trimmed().split('\t');
        if (row.size() != 7)
            qFatal("Catálogo inválido");
        const auto key = row[0] + "/";
        if (!db.contains(key + "provider") || db.contains(key + "title") || !mods.exists(row[0] + ".jar") ||
            db.value(key + "sha256").toString() != row[6])
            continue;
        db.setValue(key + "title", row[1]);
        db.setValue(key + "version", row[2]);
        db.setValue(key + "project", row[3]);
        db.setValue(key + "release", row[4]);
        db.setValue(key + "curseId", row[5]);
        if (row[0] == "sodium")
            db.setValue(key + "dependencies", QStringList{ "fabric-api" });
    }
    for (const auto& id : db.childGroups()) {
        if (!QRegularExpression("^[a-zA-Z0-9_-]{1,64}$").match(id).hasMatch())
            continue;
        db.beginGroup(id);
        auto str = [&](QString key) { return db.value(key).toString(); };
        catalog.append(Mod{ id, str("title"), str("version"), str("project"), str("release"), str("curseId"),
                            QByteArray::fromHex(db.value("sha256").toByteArray()), db.value("dependencies").toStringList(), str("provider"),
                            QUrl(str("site")) });
        db.endGroup();
    }
}

QString Profile::validate() const
{
    if (!mods.exists() || QFileInfo(mods.path()).isSymLink() || QFileInfo(registry).isSymLink())
        return "Pasta ou registro redirecionado.";
    QSet<QString> expected;
    for (const auto& m : catalog)
        expected.insert(m.id);
    if (expected.size() > 512)
        return "Limite de 512 mods por instância.";
    for (const auto& info : mods.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System))
        if (!info.isFile() || info.isSymLink() || info.size() > 128 * 1024 * 1024 || info.suffix() != "jar" ||
            !expected.contains(info.completeBaseName()))
            return "Arquivo externo bloqueado — " + info.fileName();
    QSettings receipts(QSettings::IniFormat, QSettings::UserScope, "SnowAC", "catalog");
    receipts.setFallbacksEnabled(false);
    for (const auto& m : catalog) {
        if ((m.provider != "Modrinth" && m.provider != "CurseForge") || m.release.isEmpty() || m.sha256.size() != 32)
            return "Registro inválido — " + m.id;
        if (!knownDownload(m, receipts))
            return "Download sem comprovante local. Remova e reinstale pelo catálogo — " + m.id;
        for (auto dep : m.requiresIds)
            if (!expected.contains(dep))
                return m.title + " requer " + dep;
        QFile jar(file(m));
        QCryptographicHash sha(QCryptographicHash::Sha256);
        if (!jar.open(QFile::ReadOnly) || !sha.addData(&jar) || sha.result() != m.sha256)
            return "Arquivo ausente ou alterado — " + m.title;
    }
    return {};
}

QByteArray Profile::inventory() const
{
    QByteArray list;
    for (const auto& m : catalog)
        list += m.id.toLatin1() + " " + m.sha256.toHex() + "\n";
    return list + "end\n";
}

QString Profile::save(Mod m, const QByteArray& data)
{
    if (auto error = validate(); !error.isEmpty())
        return error;
    if (catalog.size() >= 512 && std::none_of(catalog.cbegin(), catalog.cend(), [&](const auto& row) { return row.id == m.id; }))
        return "Limite de 512 mods por instância.";
    if (!QRegularExpression("^[a-zA-Z0-9_-]{1,64}$").match(m.id).hasMatch() || !data.startsWith("PK\003\004") ||
        data.size() > 128 * 1024 * 1024 || QCryptographicHash::hash(data, QCryptographicHash::Sha256) != m.sha256)
        return "Arquivo de mod inválido.";
    QSettings receipts(QSettings::IniFormat, QSettings::UserScope, "SnowAC", "catalog");
    receipts.setValue(m.provider + "/" + QString::fromLatin1(m.sha256.toHex()), receipt(m));
    receipts.sync();
    if (receipts.status() != QSettings::NoError)
        return "Não foi possível registrar o download.";
    QSaveFile out(file(m));
    if (!out.open(QFile::WriteOnly) || out.write(data) != data.size() || !out.commit())
        return "Erro ao gravar " + m.title;
    QSettings db(registry, QSettings::IniFormat);
    db.beginGroup(m.id);
    db.setValue("title", m.title);
    db.setValue("project", m.project);
    db.setValue("version", m.version);
    db.setValue("provider", m.provider);
    db.setValue("curseId", m.curseId);
    db.setValue("release", m.release);
    db.setValue("sha256", m.sha256.toHex());
    db.setValue("dependencies", m.requiresIds);
    db.setValue("site", m.site.toString());
    db.endGroup();
    db.sync();
    if (db.status() != QSettings::NoError)
        return "Falha ao gravar o registro da instância.";
    reload();
    return {};
}

QString Profile::remove(const QString& id)
{
    if (QFileInfo(mods.path()).isSymLink() || QFileInfo(registry).isSymLink())
        return "Pasta redirecionada.";
    QString path;
    for (const auto& m : catalog) {
        if (m.requiresIds.contains(id))
            return "Remova primeiro " + m.title + ".";
        if (m.id == id)
            path = file(m);
    }
    if (path.isEmpty())
        return "Mod desconhecido.";
    if (QFileInfo::exists(path) && !QFile::moveToTrash(path))
        return "Falha ao mover o mod para a lixeira.";
    QSettings db(registry, QSettings::IniFormat);
    db.remove(id);
    db.sync();
    reload();
    return db.status() == QSettings::NoError ? QString() : "Falha ao atualizar o registro.";
}
