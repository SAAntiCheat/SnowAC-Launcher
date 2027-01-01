// SPDX-License-Identifier: GPL-3.0-only
#include <QCryptographicHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QUrlQuery>
#include <memory>
#include "Controller.h"

namespace {
const QString mr = "https://api.modrinth.com/v2/", cf = "https://api.curseforge.com/v1/";
bool identifier(const QString& id)
{
    static const QRegularExpression valid(R"(\A[A-Za-z0-9_-]{1,64}\z)");
    return valid.match(id).hasMatch();
}
QString encoded(QString s)
{
    return QString::fromLatin1(QUrl::toPercentEncoding(s));
}
bool approvedHost(const QUrl& u, bool curse)
{
    return u.scheme() == "https" && u.userInfo().isEmpty() && u.port(-1) == -1 &&
           (curse ? QStringList{ "edge.forgecdn.net", "mediafilez.forgecdn.net", "media.forgecdn.net" }.contains(u.host())
                  : u.host() == "cdn.modrinth.com");
}
}  // namespace

void Controller::request(QUrl url, Done callback, bool binary)
{
    QNetworkRequest req(url);
    req.setRawHeader("User-Agent", "SnowAnticheat/SnowAC-Launcher/0.2 (github.com/SnowAnticheat/SnowAC-Launcher)");
    req.setTransferTimeout(30000);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    if (url.host() == "api.curseforge.com") {
        auto key = qgetenv("CURSEFORGE_API_KEY");
        if (key.isEmpty())
            return complete("CurseForge exige CURSEFORGE_API_KEY. O Modrinth está disponível.", true);
        req.setRawHeader("x-api-key", key);
    }
    auto* reply = network.get(req);
    connect(reply, &QNetworkReply::readyRead, reply, [reply, binary] {
        if (reply->bytesAvailable() > (binary ? 128 : 24) * 1024 * 1024)
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, callback, seq = generation, binary] {
        reply->deleteLater();
        if (seq != generation)
            return;
        auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (binary && status >= 300 && status < 400 && reply->url().host() == "edge.forgecdn.net") {
            auto dest = reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl();
            if (approvedHost(dest, true) && dest.host() != "edge.forgecdn.net")
                return request(dest, callback, true);
        }
        if (reply->error() != QNetworkReply::NoError || status != 200)
            return complete("Falha em " + reply->url().host() + " (HTTP " + QString::number(status) + "). Confira a conexão ou a chave.",
                            true);
        callback(reply->readAll());
    });
}

void Controller::search(QString text, bool curse, int offset)
{
    if (busy())
        return;
    ++generation;
    text = text.trimmed();
    const QUrl link(text);
    auto parts = link.path().split('/', Qt::SkipEmptyParts);
    bool direct = false;
    if (!link.scheme().isEmpty()) {
        if (link.scheme() == "https" && QStringList{ "modrinth.com", "www.modrinth.com" }.contains(link.host()) &&
            parts.value(0) == "mod") {
            curse = false;
            direct = true;
            text = parts.value(1);
        } else if (link.scheme() == "https" && QStringList{ "curseforge.com", "www.curseforge.com" }.contains(link.host()) &&
                   parts.value(0) == "minecraft" && parts.value(1) == "mc-mods") {
            curse = true;
            direct = true;
            text = parts.value(2);
        } else
            return complete("Cole o link de um projeto de mods do Modrinth ou CurseForge.", true);
        if (!identifier(text))
            return complete("Link de projeto inválido.", true);
    }
    QString route;
    if (curse)
        route = cf + "mods/search?gameId=432&classId=6&gameVersion=1.21.11&modLoaderType=4&sortField=2&sortOrder=desc&pageSize=16&index=" +
                QString::number(offset) + (direct ? "&slug=" : "&searchFilter=") + encoded(text);
    else if (direct)
        route = mr + "project/" + text;
    else
        route = mr + "search?limit=16&offset=" + QString::number(offset) + "&index=" + (text.isEmpty() ? "downloads" : "relevance") +
                "&query=" + encoded(text) + "&facets=" + encoded(R"([["project_type:mod"],["categories:fabric"],["versions:1.21.11"]])");
    emit state("Consultando catálogo…");
    request(QUrl(route), [this, curse, direct](QByteArray data) {
        auto doc = QJsonDocument::fromJson(data).object();
        auto items = direct && !curse ? QJsonArray{ doc } : doc[curse ? "data" : "hits"].toArray();
        QList<Project> projects;
        for (auto item : items) {
            auto o = item.toObject();
            auto id = curse ? QString::number(o["id"].toInt()) : o[direct ? "id" : "project_id"].toString();
            if (!identifier(id) || (!curse && (o["project_type"] != "mod" || o["client_side"] == "unsupported")))
                continue;
            auto slug = o["slug"].toString();
            projects.append(Project{ id, o[curse ? "name" : "title"].toString(), o[curse ? "summary" : "description"].toString(),
                                     QUrl((curse ? "https://www.curseforge.com/minecraft/mc-mods/" : "https://modrinth.com/mod/") + slug),
                                     QUrl(curse ? o["logo"].toObject()["thumbnailUrl"].toString() : o["icon_url"].toString()), curse });
        }
        emit state(projects.isEmpty() ? "Nenhum mod compatível encontrado." : "Catálogo atualizado.");
        emit results(projects);
    });
}

QList<Release> Controller::parse(const Project& p, const QByteArray& data)
{
    auto doc = QJsonDocument::fromJson(data);
    auto array = p.curse ? doc.object()["data"].toArray() : doc.array();
    QList<Release> versions;
    for (auto v : array) {
        auto o = v.toObject();
        Release r;
        auto& m = r.mod;
        m.title = p.title;
        m.site = p.site;
        m.provider = p.curse ? "CurseForge" : "Modrinth";
        if (p.curse) {
            auto games = o["gameVersions"].toArray();
            if (!games.contains("1.21.11") || !games.contains("Fabric") || o["modId"].toInt() != p.project.toInt() ||
                !o["isAvailable"].toBool() || o["releaseType"].toInt() != 1)
                continue;
            m.curseId = p.project;
            m.id = "cf-" + p.project;
            m.release = QString::number(o["id"].toInt());
            m.version = o["displayName"].toString();
            r.url = QUrl(o["downloadUrl"].toString());
            for (auto hash : o["hashes"].toArray())
                if (hash.toObject()["algo"].toInt() == 1)
                    r.digest = QByteArray::fromHex(hash.toObject()["value"].toString().toLatin1());
            if (r.digest.size() != 20)
                continue;
            for (auto d : o["dependencies"].toArray())
                if (d.toObject()["relationType"].toInt() == 3)
                    r.dependencies.append({ QString::number(d.toObject()["modId"].toInt()), {} });
        } else {
            if (o["project_id"] != p.project || !o["game_versions"].toArray().contains("1.21.11") ||
                !o["loaders"].toArray().contains("fabric") || o["version_type"] != "release")
                continue;
            m.project = p.project;
            m.id = "mr-" + p.project;
            m.release = o["id"].toString();
            m.version = o["version_number"].toString();
            for (auto f : o["files"].toArray()) {
                auto file = f.toObject();
                if (!file["primary"].toBool())
                    continue;
                r.url = QUrl(file["url"].toString());
                r.digest = QByteArray::fromHex(file["hashes"].toObject()["sha512"].toString().toLatin1());
            }
            if (r.digest.size() != 64 || !r.url.path().startsWith("/data/" + m.project + "/versions/" + m.release + "/"))
                continue;
            for (auto d : o["dependencies"].toArray())
                if (d.toObject()["dependency_type"] == "required")
                    r.dependencies.append({ d.toObject()["project_id"].toString(), d.toObject()["version_id"].toString() });
        }
        if (!approvedHost(r.url, p.curse) || !r.url.path().endsWith(".jar") || !identifier(m.release))
            continue;
        versions.append(r);
    }
    return versions;
}

void Controller::list(Project p, std::function<void(QList<Release>)> done)
{
    if (!identifier(p.project))
        return complete("Projeto ou dependência sem identificação válida.", true);
    auto route = p.curse ? cf + "mods/" + p.project + "/files?gameVersion=1.21.11&modLoaderType=4&pageSize=50"
                         : mr + "project/" + p.project + "/version?game_versions=%5B%221.21.11%22%5D&loaders=%5B%22fabric%22%5D";
    request(QUrl(route), [this, p, done](QByteArray data) {
        auto versions = parse(p, data);
        auto existing = profile.matching(p.project, p.curse);
        for (auto& v : versions)
            if (!existing.isEmpty())
                v.mod.id = existing;
        done(versions);
    });
}

void Controller::versions(Project p)
{
    if (busy())
        return;
    ++generation;
    emit state("Consultando as versões de " + p.title + "…");
    list(p, [this](QList<Release> rows) {
        emit releases(rows);
        emit state(rows.isEmpty() ? "Nenhuma versão estável disponível para este perfil." : "Versões compatíveis com Fabric 1.21.11.");
    });
}

void Controller::complete(QString message, bool error)
{
    downloading = false;
    updates.clear();
    emit state(message, error);
}

void Controller::install(Release r)
{
    if (busy())
        return;
    if (auto err = profile.validate(); !err.isEmpty())
        return complete(err, true);
    ++generation;
    downloading = true;
    resolve(r, {}, [this, r] { complete(r.mod.title + " instalado."); });
}

void Controller::resolve(Release r, QSet<QString> path, std::function<void()> done)
{
    auto& m = r.mod;
    bool curse = m.provider == "CurseForge";
    if (path.contains(m.id) || path.size() >= 32)
        return complete("Dependências circulares ou profundas demais.", true);
    emit state("Preparando " + m.title + "…");
    if (!r.dependencies.isEmpty()) {
        auto [id, pin] = r.dependencies.takeFirst();
        auto existing = profile.matching(id, curse);
        if (!existing.isEmpty()) {
            for (auto other : profile.catalog)
                if (other.id == existing && (pin.isEmpty() || pin == other.release)) {
                    m.requiresIds << existing;
                    return resolve(r, path, done);
                }
        }
        if (!identifier(id))
            return complete("Dependência sem projeto identificável.", true);
        path.insert(m.id);
        auto route = curse ? cf + "mods/" + id : mr + "project/" + id;
        request(QUrl(route), [this, r, id, pin, path, done, curse](QByteArray data) mutable {
            auto o = QJsonDocument::fromJson(data).object();
            if (curse)
                o = o["data"].toObject();
            Project dep{
                id, o[curse ? "name" : "title"].toString(),
                {}, QUrl((curse ? "https://www.curseforge.com/minecraft/mc-mods/" : "https://modrinth.com/mod/") + o["slug"].toString()),
                {}, curse
            };
            if (dep.title.isEmpty() || (!curse && o["project_type"] != "mod"))
                return complete("Dependência inválida.", true);
            list(dep, [this, r, pin, path, done, dep](QList<Release> choices) mutable {
                for (auto v : choices)
                    if (pin.isEmpty() || pin == v.mod.release) {
                        r.mod.requiresIds << v.mod.id;
                        return resolve(v, path, [this, r, path, done]() mutable {
                            path.remove(r.mod.id);
                            resolve(r, path, done);
                        });
                    }
                complete("Dependência incompatível — " + dep.title, true);
            });
        });
        return;
    }
    emit state("Baixando " + m.title + "…");
    request(
        r.url,
        [this, r, done, curse](QByteArray data) mutable {
            if (QCryptographicHash::hash(data, curse ? QCryptographicHash::Sha1 : QCryptographicHash::Sha512) != r.digest)
                return complete("Download divergente. Arquivo descartado.", true);
            r.mod.sha256 = QCryptographicHash::hash(data, QCryptographicHash::Sha256);
            for (auto old : profile.catalog)
                if (old.id != r.mod.id && (old.sha256 == r.mod.sha256 || old.title.compare(r.mod.title, Qt::CaseInsensitive) == 0))
                    return complete("Mod já presente por outra fonte.", true);
            if (auto error = profile.save(r.mod, data); !error.isEmpty())
                return complete(error, true);
            emit log(r.mod.title + "  " + r.mod.version + "  ·  " + r.mod.provider);
            ++changes;
            done();
        },
        true);
}

void Controller::updateAll()
{
    if (busy())
        return;
    if (auto error = profile.validate(); !error.isEmpty())
        return complete(error, true);
    ++generation;
    downloading = true;
    changes = 0;
    for (auto m : profile.catalog)
        updates.enqueue(m);
    nextUpdate();
}

void Controller::nextUpdate()
{
    if (updates.isEmpty())
        return complete(changes ? QString("%1 arquivo(s) atualizado(s).").arg(changes) : "Os mods já estão atualizados.");
    auto m = updates.dequeue();
    bool curse = m.provider == "CurseForge";
    emit state("Verificando " + m.title + "…");
    list({ curse ? m.curseId : m.project, m.title, {}, m.site, {}, curse }, [this, m](QList<Release> rows) {
        if (rows.isEmpty())
            return complete("Sem versão estável disponível para " + m.title, true);
        if (rows.first().mod.release == m.release)
            return nextUpdate();
        resolve(rows.first(), {}, [this] { nextUpdate(); });
    });
}
