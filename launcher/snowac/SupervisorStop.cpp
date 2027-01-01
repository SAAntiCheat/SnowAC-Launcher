// SPDX-License-Identifier: GPL-3.0-only
#include "SupervisorStop.h"

#include "LoggedProcess.h"

namespace SnowSession {
namespace {
SupervisorStop* controller(const QProcess& process)
{
    return process.findChild<SupervisorStop*>(QString(), Qt::FindDirectChildrenOnly);
}
}  // namespace

bool SupervisorStop::requested(const QProcess& process)
{
    const auto* stop = controller(process);
    return stop && stop->m_requested;
}

void SupervisorStop::request(QProcess& process)
{
    if (process.state() == QProcess::NotRunning)
        return;
    auto* stop = controller(process);
    if (!stop)
        stop = new SupervisorStop(process);
    if (stop->m_requested)
        return;
    stop->m_requested = true;
    if (process.state() == QProcess::Running)
        stop->terminate();
}

SupervisorStop::SupervisorStop(QProcess& process) : QObject(&process), m_process(process)
{
    m_deadline.setSingleShot(true);
    m_deadline.setTimerType(Qt::PreciseTimer);
    connect(&process, &QProcess::stateChanged, this, [this](QProcess::ProcessState state) {
        if (state == QProcess::Running) {
            // A cancellation can arrive while QProcess is still starting.
            if (m_requested)
                terminate();
            return;
        }
        m_deadline.stop();
        m_pid = 0;
        // Keep cancellation visible to finished handlers until this object is reused.
        if (state == QProcess::Starting)
            m_requested = false;
    });
    connect(&m_deadline, &QTimer::timeout, this, [this] {
        if (!m_requested || m_process.state() != QProcess::Running || m_pid <= 0 || m_process.processId() != m_pid)
            return;
        if (auto* logged = qobject_cast<LoggedProcess*>(&m_process))
            logged->kill();
        else
            m_process.kill();
    });
}

void SupervisorStop::terminate()
{
    if (m_deadline.isActive())
        return;
    m_pid = m_process.processId();
    m_deadline.start(5000);
    m_process.terminate();
}
}  // namespace SnowSession
