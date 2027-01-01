// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QProcess>
#include <QTimer>

class QDir;

namespace SnowSession {
// Per-launch selection only. The supervisor always verifies the runtime again at launch.
inline constexpr auto javaPathProperty = "snowacJavaPath";

class JavaPreflight final : public QObject {
    Q_OBJECT
   public:
    enum class Source { Global, Instance };

    JavaPreflight();
    ~JavaPreflight() override;
    void start(const QDir& installation, const QString& java, Source source = Source::Global, int timeoutMs = 90000);
    void cancel();

   signals:
    void validated(QString path, QString version, QString arch, QString vendor);
    void failed(QString message);
    void cancelled();

   private:
    void stop(const QString& reason);
    void finish(int code, QProcess::ExitStatus status);

    QTimer m_timer;
    QProcess* const m_process;
    Source m_source = Source::Global;
    QString m_java;
    QString m_failure;
    bool m_cancelled = false;
};
}  // namespace SnowSession
