// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QNetworkAccessManager>
#include <QProcess>
#include <QQueue>
#include <functional>
#include "Profile.h"

struct Project {
    QString project, title, summary;
    QUrl site, icon;
    bool curse = false;
};
struct Release {
    Mod mod;
    QByteArray digest;
    QUrl url;
    QList<QPair<QString, QString>> dependencies;
};
class Controller : public QObject {
    Q_OBJECT
   public:
    explicit Controller(const QString& root);
    Profile profile;
    Instance instance;
    bool busy() const { return downloading || running(); }
    bool running() const { return process.state() != QProcess::NotRunning; }
    void start(QString player, bool check);
    void stop();
    void exportProfile(const QString& path);
    void search(QString text, bool curse, int offset = 0);
    void versions(Project project);
    void install(Release release);
    void updateAll();
    void remove(QString id);
    void select(const QString& root, Instance selected);
    static QList<Release> parse(const Project& p, const QByteArray& json);
   signals:
    void state(QString message, bool error = false);
    void log(QString line);
    void results(QList<Project> projects);
    void releases(QList<Release> versions);

   private:
    QProcess process;
    QNetworkAccessManager network;
    bool downloading = false, checking = false, stopping = false;
    int generation = 0;
    QByteArray buffer;
    void readOutput();
    using Done = std::function<void(QByteArray)>;
    void request(QUrl url, Done callback, bool binary = false);
    void list(Project p, std::function<void(QList<Release>)> done);
    void complete(QString message, bool error = false);
    void resolve(Release release, QSet<QString> path, std::function<void()> done);
    void nextUpdate();
    QQueue<Mod> updates;
    int changes = 0;
};
