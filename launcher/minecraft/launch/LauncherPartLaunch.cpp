// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 * This file incorporates work covered by the following copyright and
 * permission notice:
 *
 *      Copyright 2013-2021 MultiMC Contributors
 *
 *      Licensed under the Apache License, Version 2.0 (the "License");
 *      you may not use this file except in compliance with the License.
 *      You may obtain a copy of the License at
 *
 *          http://www.apache.org/licenses/LICENSE-2.0
 *
 *      Unless required by applicable law or agreed to in writing, software
 *      distributed under the License is distributed on an "AS IS" BASIS,
 *      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *      See the License for the specific language governing permissions and
 *      limitations under the License.
 */

#include "LauncherPartLaunch.h"
#include "SnowSession.h"

#include <QCoreApplication>
#include <QDir>
#include <QRegularExpression>
#include <QStandardPaths>

#include "Application.h"
#include "FileSystem.h"
#include "launch/LaunchTask.h"
#include "minecraft/MinecraftInstance.h"

#ifdef Q_OS_LINUX
#include "snowac/JavaPreflight.h"
#include "snowac/SupervisorStop.h"
#endif

#if defined(Q_OS_LINUX) && defined(ENABLE_GAMEMODE)
#include <QTimer>
#include "gamemode_client.h"
#endif

LauncherPartLaunch::LauncherPartLaunch(LaunchTask* parent)
    : LaunchStep(parent)
    , m_process(parent->instance()->getJavaVersion().defaultsToUtf8() ? QStringConverter::Utf8 : QStringConverter::System)
{
    if (parent->instance()->settings()->get("CloseAfterLaunch").toBool()) {
        static const QRegularExpression s_settingUser(".*Setting user.+", QRegularExpression::CaseInsensitiveOption);
        std::shared_ptr<QMetaObject::Connection> connection{ new QMetaObject::Connection };
        *connection =
            connect(&m_process, &LoggedProcess::log, this, [connection](const QStringList& lines, [[maybe_unused]] MessageLevel level) {
                if (lines.filter(s_settingUser).length() != 0) {
                    APPLICATION->closeAllWindows();
                    disconnect(*connection);
                }
            });
    }

    connect(&m_process, &LoggedProcess::log, this, &LauncherPartLaunch::logLines);
    connect(&m_process, &LoggedProcess::stateChanged, this, &LauncherPartLaunch::on_state);
}

void LauncherPartLaunch::executeTask()
{
    QString jarPath = APPLICATION->getJarPath("NewLaunch.jar");
    if (jarPath.isEmpty()) {
        const char* reason = QT_TR_NOOP("Launcher library could not be found. Please check your installation.");
        emit logLine(tr(reason), MessageLevel::Fatal);
        emitFailed(reason);
        return;
    }

    auto* instance = m_parent->instance();

    QString legacyJarPath;
    if (instance->getLauncher() == "legacy" || instance->shouldApplyOnlineFixes()) {
        legacyJarPath = APPLICATION->getJarPath("NewLaunchLegacy.jar");
        if (legacyJarPath.isEmpty()) {
            const char* reason = QT_TR_NOOP("Legacy launcher library could not be found. Please check your installation.");
            emit logLine(tr(reason), MessageLevel::Fatal);
            emitFailed(reason);
            return;
        }
    }

#ifdef Q_OS_LINUX
    // Prism keeps the account. No Microsoft credentials enter the offline sandbox.
    auto local = std::make_shared<AuthSession>(*m_session);
    local->MakeOffline(local->player_name);
    m_launchScript = instance->createLaunchScript(local, m_targetToJoin);
#else
    m_launchScript = instance->createLaunchScript(m_session, m_targetToJoin);
#endif
    QStringList args = instance->javaArguments();
#ifdef Q_OS_LINUX
    emit logLine("SnowAC · Memória Java " + SnowSession::memorySummary(args), MessageLevel::Launcher);
#else
    QString allArgs = args.join(" ");
    emit logLine("Java arguments:\n  " + m_parent->censorPrivateInfo(allArgs) + "\n", MessageLevel::Launcher);
#endif

    auto javaPath = FS::ResolveExecutable(instance->settings()->get("JavaPath").toString());

#ifdef Q_OS_LINUX
    if (javaPath.isEmpty() || javaPath != m_parent->property(SnowSession::javaPathProperty).toString()) {
        const auto error = QStringLiteral("SnowAC · A seleção do Java mudou. Confira as configurações e inicie novamente.");
        emit logLine(error, MessageLevel::Fatal);
        emitFailed(error);
        return;
    }
    QProcessEnvironment host;
    for (auto name : { "XDG_RUNTIME_DIR", "WAYLAND_DISPLAY", "LANG", "PATH", "HOME" })
        host.insert(name, qEnvironmentVariable(name));
    const auto game = instance->createLaunchEnvironment();
    for (const auto* name : { "DRI_PRIME", "__NV_PRIME_RENDER_OFFLOAD", "__NV_PRIME_RENDER_OFFLOAD_PROVIDER",
                              "__GLX_VENDOR_LIBRARY_NAME", "__VK_LAYER_NV_optimus", "MESA_LOADER_DRIVER_OVERRIDE",
                              "GALLIUM_DRIVER", "LIBGL_KOPPER_DRI2", "vblank_mode", "__GL_SYNC_TO_VBLANK",
                              "MESA_SHADER_CACHE_MAX_SIZE", "PULSE_SINK" }) {
        if (game.contains(name))
            host.insert(QString("SNOWAC_GAME_") + name, game.value(name));
    }
    if (instance->settings()->get("EnableMangoHud").toBool() && APPLICATION->capabilities().testFlag(Application::SupportsMangoHud))
        host.insert("SNOWAC_GAME_MANGOHUD", "1");
    m_process.setProcessEnvironment(host);
#else
    m_process.setProcessEnvironment(instance->createLaunchEnvironment());
#endif

    // make detachable - this will keep the process running even if the object is destroyed
    m_process.setDetachable(true);

    auto classPath = instance->getClassPath();
    classPath.prepend(jarPath);

    if (!legacyJarPath.isEmpty()) {
        classPath.prepend(legacyJarPath);
    }

#ifndef Q_OS_LINUX
    auto natPath = instance->getNativePath();
#ifdef Q_OS_WIN
    natPath = FS::getPathNameInLocal8bit(natPath);
#endif
    args << "-Djava.library.path=" + natPath;
#endif

    args << "-cp";
#ifdef Q_OS_WIN
    QStringList processed;
    for (auto& item : classPath) {
        processed << FS::getPathNameInLocal8bit(item);
    }
    args << processed.join(';');
#else
    args << classPath.join(':');
#endif
    args << "org.prismlauncher.EntryPoint";

#ifdef Q_OS_LINUX
    QStringList containerArgs;
    auto error = SnowSession::prepare(*instance, javaPath, containerArgs);
    if (error.isEmpty())
        error = SnowSession::configureSupervisor(m_process, QDir(QCoreApplication::applicationDirPath()), containerArgs + args);
    if (!error.isEmpty()) {
        emit logLine(error, MessageLevel::Fatal);
        emitFailed(error);
        return;
    }
    emit logLine("SnowAC · Solicitando ao supervisor a validação da publicação para a sessão local sem rede.", MessageLevel::Launcher);
    m_process.start();
#else
    QString wrapperCommandStr = instance->getWrapperCommand().trimmed();
    if (!wrapperCommandStr.isEmpty()) {
        auto wrapperArgs = m_parent->substituteVariables(wrapperCommandStr);
        auto wrapperCommand = wrapperArgs.takeFirst();
        auto realWrapperCommand = QStandardPaths::findExecutable(wrapperCommand);
        if (realWrapperCommand.isEmpty()) {
            const char* reason = QT_TR_NOOP("The wrapper command \"%1\" couldn't be found.");
            emit logLine(tr(reason).arg(wrapperCommand), MessageLevel::Fatal);
            emitFailed(QString(reason).arg(wrapperCommand));
            return;
        }
        emit logLine("Wrapper command is:\n" + wrapperCommandStr + "\n\n", MessageLevel::Launcher);
        args.prepend(javaPath);
        m_process.start(wrapperCommand, wrapperArgs + args);
    } else {
        m_process.start(javaPath, args);
    }

#endif

#ifdef Q_OS_LINUX
    if (!instance->settings()->get("EnableFeralGamemode").toBool())
        return;
#ifdef ENABLE_GAMEMODE
    // The supervisor starts Xwayland and verifies mods before creating the JVM.
    // Poll only during startup, without blocking the launcher or exporting D-Bus.
    auto* timer = new QTimer(this);
    timer->setInterval(150);
    connect(timer, &QTimer::timeout, this, [this, timer, remaining = 200]() mutable {
        if (SnowSession::SupervisorStop::requested(m_process)) {
            timer->stop();
            return;
        }
        if (!--remaining) {
            timer->stop();
            emit logLine(tr("SnowAC · GameMode: JVM not found. Continuing without GameMode."), MessageLevel::Warning);
            return;
        }
        if (m_process.state() != LoggedProcess::Running)
            return;
        const auto pid = static_cast<pid_t>(SnowSession::javaProcess(m_process.processId()));
        if (!pid)
            return;
        timer->stop();
        if (gamemode_request_start_for(pid) < 0) {
            emit logLine(tr("SnowAC · GameMode: %1").arg(QString::fromLocal8Bit(gamemode_error_string())), MessageLevel::Warning);
            return;
        }
        if (gamemode_query_status_for(pid) == 2)
            emit logLine(tr("SnowAC · GameMode active for Java (PID %1).").arg(pid), MessageLevel::Launcher);
        else
            emit logLine(tr("SnowAC · GameMode registration could not be confirmed for Java (PID %1).").arg(pid), MessageLevel::Warning);

        connect(&m_process, &LoggedProcess::stateChanged, this, [pid](LoggedProcess::State state) {
            if (state == LoggedProcess::Finished || state == LoggedProcess::Crashed || state == LoggedProcess::Aborted)
                gamemode_request_end_for(pid);
        });
    });
    connect(&m_process, &LoggedProcess::stateChanged, timer, [timer](LoggedProcess::State state) {
        if (state != LoggedProcess::Starting && state != LoggedProcess::Running)
            timer->stop();
    });
    timer->start();
#else
    emit logLine(tr("SnowAC · This build does not include GameMode."), MessageLevel::Warning);
#endif
#endif
}

void LauncherPartLaunch::on_state(LoggedProcess::State state)
{
#ifdef Q_OS_LINUX
    if (state != LoggedProcess::Starting && SnowSession::SupervisorStop::requested(m_process)) {
        if (state == LoggedProcess::Running)
            return;
        m_parent->setProperty(SnowSession::cancelledProperty, true);
        m_parent->setPid(-1);
        m_parent->instance()->setMinecraftRunning(false);
        if (m_parent->instance()->settings()->get("CloseAfterLaunch").toBool())
            APPLICATION->showMainWindow();
        emit logLine("SnowAC · Sessão cancelada.", MessageLevel::Launcher);
        emitAborted();
        return;
    }
#endif
    switch (state) {
        case LoggedProcess::FailedToStart: {
            //: Error message displayed if instace can't start
            const char* reason = QT_TR_NOOP("Could not launch Minecraft: %1");
            emit logLine(tr(reason).arg(m_process.errorString()), MessageLevel::Fatal);
            emitFailed(QString(reason).arg(m_process.errorString()));
            return;
        }
        case LoggedProcess::Aborted:
        case LoggedProcess::Crashed: {
            m_parent->setPid(-1);
            m_parent->instance()->setMinecraftRunning(false);
            emitFailed("Game crashed.");
            return;
        }
        case LoggedProcess::Finished: {
            auto* instance = m_parent->instance();
            if (instance->settings()->get("CloseAfterLaunch").toBool()) {
                APPLICATION->showMainWindow();
            }

            m_parent->setPid(-1);
            m_parent->instance()->setMinecraftRunning(false);
            // if the exit code wasn't 0, report this as a crash
            auto exitCode = m_process.exitCode();
#ifdef Q_OS_LINUX
            const auto refusal = SnowSession::publicationFailure(exitCode);
            if (!refusal.isEmpty()) {
                emit logLine(refusal, MessageLevel::Fatal);
                emitFailed(refusal);
                return;
            }
#endif
            if (exitCode != 0) {
                emitFailed("Game crashed.");
                return;
            }
            // FIXME: make this work again
            //  m_postlaunchprocess.processEnvironment().insert("INST_EXITCODE", QString(exitCode));
            //  run post-exit
            emitSucceeded();
            break;
        }
        case LoggedProcess::Running:
#ifndef Q_OS_LINUX
            emit logLine(QString("Minecraft process ID: %1\n\n").arg(m_process.processId()), MessageLevel::Launcher);
#endif
            m_parent->setPid(m_process.processId());
            // send the launch script to the launcher part
            m_process.write(m_launchScript.toUtf8());

            mayProceed = true;
            emit readyForLaunch();
            break;
        default:
            break;
    }
}

void LauncherPartLaunch::setWorkingDirectory(const QString& wd)
{
    m_process.setWorkingDirectory(wd);
}

void LauncherPartLaunch::proceed()
{
    if (mayProceed) {
        m_parent->instance()->setMinecraftRunning(true);
        QString launchString("launch\n");
        m_process.write(launchString.toUtf8());
        mayProceed = false;
    }
}

bool LauncherPartLaunch::abort()
{
#ifdef Q_OS_LINUX
    mayProceed = false;
    SnowSession::SupervisorStop::request(m_process);
#else
    if (mayProceed) {
        mayProceed = false;
        QString launchString("abort\n");
        m_process.write(launchString.toUtf8());
    } else {
        auto state = m_process.state();
        if (state == LoggedProcess::Running || state == LoggedProcess::Starting) {
            m_process.kill();
        }
    }
#endif
    return true;
}
