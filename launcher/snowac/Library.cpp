// SPDX-License-Identifier: GPL-3.0-only
#include "Library.h"
#include <QBuffer>
#include <QDateTime>
#include <QPainter>
#include <QRegularExpression>
#include <QSettings>
#include <QUuid>

Library::Library(QString dir) : root(dir), settings(dir + "/launcher.ini", QSettings::IniFormat)
{
    int count = settings.beginReadArray("instances");
    QSet<QString> ids;
    for (int i = 0; i < count; ++i) {
        settings.setArrayIndex(i);
        auto val = [&](QString k) { return settings.value(k).toString(); };
        auto id = val("id");
        if ((id != "fabric-1.21.11" && !QRegularExpression("^[a-f0-9]{32}$").match(id).hasMatch()) || ids.contains(id))
            continue;
        ids.insert(id);
        instances.append({ id, val("title"), val("loader"), val("icon"), qBound(1024, val("memory").toInt(), 8192),
                           settings.value("fullscreen").toBool(), val("graphics") });
    }
    settings.endArray();
    if (instances.isEmpty())
        instances.append({ "fabric-1.21.11", "Minecraft", "0.20.1", "snow" });
    count = settings.beginReadArray("accounts");
    for (int i = 0; i < count; ++i) {
        settings.setArrayIndex(i);
        auto name = settings.value("name").toString();
        if (!Profile::validName(name))
            continue;
        QPixmap image;
        image.loadFromData(settings.value("face").toByteArray(), "PNG");
        accounts.append(
            { name, settings.value("provider").toString(), settings.value("uuid").toString(), image.isNull() ? fallback(name) : image });
    }
    settings.endArray();
    if (accounts.isEmpty()) {
        for (auto name : QSettings().value("offline/players", QStringList{ "SnowLab" }).toStringList()) {
            if (Profile::validName(name))
                accounts.append({ name, "Offline", {}, fallback(name) });
        }
        if (accounts.isEmpty())
            accounts.append({ "SnowLab", "Offline", {}, fallback("SnowLab") });
    }
    selected = qBound(0, settings.value("active").toInt(), int(instances.size() - 1));
    player = qBound(0, settings.value("player").toInt(), int(accounts.size() - 1));
}

QString Library::folder(int i) const
{
    return QDir(root).absoluteFilePath(instances.at(i).id);
}

bool Library::eraseInstance(int i)
{
    if (i < 0 || i >= instances.size() || instances.size() == 1)
        return false;
    // Archive instead of removing worlds or configuration.
    auto path = folder(i);
    if (QFileInfo::exists(path) && !QDir().rename(path, path + ".archived-" + QUuid::createUuid().toString(QUuid::Id128)))
        return false;
    instances.removeAt(i);
    selected = 0;
    save();
    return true;
}
bool Library::addAccount(Account a)
{
    if (!Profile::validName(a.name))
        return false;
    if (a.avatar.isNull())
        a.avatar = fallback(a.name);
    for (int i = 0; i < accounts.size(); ++i) {
        if (accounts[i].provider == a.provider &&
            (a.uuid.isEmpty() ? accounts[i].name.compare(a.name, Qt::CaseInsensitive) == 0 : accounts[i].uuid == a.uuid)) {
            player = i;
            accounts[i] = a;
            save();
            return true;
        }
    }
    accounts.append(a);
    player = accounts.size() - 1;
    save();
    return true;
}

void Library::save()
{
    settings.setValue("active", selected);
    settings.setValue("player", player);
    settings.remove("instances");
    settings.beginWriteArray("instances");
    for (int i = 0; i < instances.size(); ++i) {
        settings.setArrayIndex(i);
        auto v = instances.at(i);
        settings.setValue("id", v.id);
        settings.setValue("title", v.title);
        settings.setValue("loader", v.loader);
        settings.setValue("icon", v.icon);
        settings.setValue("memory", v.memory);
        settings.setValue("fullscreen", v.fullscreen);
        settings.setValue("graphics", v.graphics);
    }
    settings.endArray();
    settings.remove("accounts");
    settings.beginWriteArray("accounts");
    for (int i = 0; i < accounts.size(); ++i) {
        settings.setArrayIndex(i);
        auto a = accounts.at(i);
        settings.setValue("name", a.name);
        settings.setValue("provider", a.provider);
        settings.setValue("uuid", a.uuid);
        QBuffer data;
        data.open(QIODevice::WriteOnly);
        a.avatar.save(&data, "PNG");
        settings.setValue("face", data.data());
    }
    settings.endArray();
    settings.sync();
}
QPixmap Library::face(const QImage& image)
{
    int u = image.width() / 64;
    if (u < 1 || u > 16 || image.width() != 64 * u || (image.height() != 32 * u && image.height() != 64 * u))
        return {};
    QPixmap face = QPixmap::fromImage(image.copy(8 * u, 8 * u, 8 * u, 8 * u));
    QPainter p(&face);
    p.drawImage(0, 0, image.copy(40 * u, 8 * u, 8 * u, 8 * u));
    p.end();
    return face.scaled(64, 64);
}
QPixmap Library::fallback(QString name)
{
    QPixmap pm(8, 8);
    pm.fill(QColor("#e6b08f"));
    QPainter p(&pm);
    auto color = QColor::fromHsv((name.size() * 31 + name[0].unicode()) % 360, 133, 121);
    p.fillRect(0, 0, 8, 2, color);
    p.fillRect(0, 2, 2, 1, color);
    p.fillRect(7, 2, 1, 2, color);
    p.fillRect(1, 4, 6, 1, Qt::white);
    p.fillRect(2, 4, 1, 1, color);
    p.fillRect(5, 4, 1, 1, color);
    p.fillRect(3, 4, 2, 1, QColor("#e6b08f"));
    p.fillRect(3, 5, 2, 1, QColor("#c78067"));
    p.fillRect(3, 6, 2, 1, QColor("#753e40"));
    p.end();
    return pm.scaled(64, 64);
}
