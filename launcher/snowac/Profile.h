// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QDir>
#include <QJsonObject>
#include <QUrl>

struct Mod {
    QString id, title, version, project, release, curseId;
    QByteArray sha256;
    QStringList requiresIds;
    QString provider;
    QUrl site;
};

struct Instance {
    QString id, title, loader, icon;
    int memory = 2048;
    bool fullscreen = false;
    QString graphics;
};

class Profile {
   public:
    explicit Profile(const QString& root);
    QDir mods;
    QList<Mod> catalog;
    QString validate() const;
    static bool validName(const QString& text);
    QString matching(const QString& project, bool curse) const;
    QString file(const Mod& mod) const { return mods.filePath(mod.id + ".jar"); }
    QByteArray inventory() const;
    QString save(Mod mod, const QByteArray& data);
    QString remove(const QString& id);
    void reload();

   private:
    QString registry;
};
