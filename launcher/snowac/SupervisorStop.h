// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QProcess>
#include <QTimer>

namespace SnowSession {
// Only the current launch task carries this marker, never instance settings.
inline constexpr auto cancelledProperty = "snowacSupervisorCancelled";

// One shutdown deadline per QProcess. A repeated request cannot shorten or extend it.
class SupervisorStop final : public QObject {
    Q_OBJECT
   public:
    static void request(QProcess& process);
    static bool requested(const QProcess& process);

   private:
    explicit SupervisorStop(QProcess& process);
    void terminate();

    QProcess& m_process;
    QTimer m_deadline;
    qint64 m_pid = 0;
    bool m_requested = false;
};
}  // namespace SnowSession
