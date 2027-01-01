// SPDX-License-Identifier: GPL-3.0-only
#include "JavaPreflight.h"
#include "SupervisorStop.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

#include "FileSystem.h"
#include "minecraft/launch/SnowSession.h"

namespace SnowSession {
namespace {
constexpr qint64 maxReply = 4096;
const auto invalidReply = QStringLiteral("SnowAC · Resposta inválida ao conferir o Java. Repare a instalação do SnowAC.");
const auto checkFailed = QStringLiteral("SnowAC · O supervisor não concluiu a verificação do Java. Confira a instalação do SnowAC.");

QString selectionError(JavaPreflight::Source source)
{
    const auto action = source == JavaPreflight::Source::Instance
                            ? QStringLiteral("O Java da instância tem prioridade sobre o global. Em Editar → Configurações → Java, ")
                            : QStringLiteral("A instância usa o Java global. Em Configurações → Java, ");
    return QStringLiteral("SnowAC · Java incompatível ou inacessível. ") + action +
           QStringLiteral("selecione o bin/java do Temurin 21.0.13.1+2 para Linux x86_64.");
}

QString preflightError(int code, JavaPreflight::Source source)
{
    // These statuses are local to --prism-preflight-v1. Never display process output or paths.
    switch (code) {
        case 65:
            return selectionError(source);
        case 78:
            return QStringLiteral(
                "SnowAC · O supervisor recusou a publicação ou as permissões do ambiente. "
                "Use uma sessão sem privilégios e confira a instalação do SnowAC.");
        case 1:
            return QStringLiteral("SnowAC · Falha ao preparar a verificação do Java. Confira o espaço livre e as permissões em /tmp.");
        case 130:
            return QStringLiteral("SnowAC · Verificação do Java interrompida. Tente novamente.");
        default:
            return checkFailed;
    }
}
}  // namespace

JavaPreflight::JavaPreflight() : m_process(new QProcess(this))
{
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        stop(QStringLiteral("SnowAC · O tempo para conferir o Java expirou. Tente novamente ou repare a instalação do SnowAC."));
    });
    connect(m_process, &QProcess::readyReadStandardOutput, this, [this] {
        if (m_cancelled || !m_failure.isEmpty() || m_process->bytesAvailable() > maxReply) {
            m_process->readAllStandardOutput();
            stop(invalidReply);
        }
    });
    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            finish(-1, QProcess::CrashExit);
        } else if (error != QProcess::Crashed) {
            stop(checkFailed);
        }
    });
    connect(m_process, &QProcess::finished, this, &JavaPreflight::finish);
}

JavaPreflight::~JavaPreflight()
{
    if (m_process->state() == QProcess::NotRunning)
        return;
    // Keep a pending shutdown alive without blocking a closing launch step.
    m_process->disconnect(this);
    m_process->setParent(nullptr);
    connect(m_process, &QProcess::readyReadStandardOutput, m_process, [process = m_process] { process->readAllStandardOutput(); });
    connect(m_process, &QProcess::stateChanged, m_process, [process = m_process](QProcess::ProcessState state) {
        if (state == QProcess::NotRunning)
            process->deleteLater();
    });
    SupervisorStop::request(*m_process);
}

void JavaPreflight::start(const QDir& installation, const QString& java, Source source, int timeoutMs)
{
    if (m_process->state() != QProcess::NotRunning)
        return;
    m_cancelled = false;
    m_failure.clear();
    const auto error = installationError(installation);
    if (!error.isEmpty()) {
        emit failed(error);
        return;
    }
    m_source = source;
    m_java = FS::ResolveExecutable(java);
    if (m_java.isEmpty() || !QFileInfo(m_java).isFile()) {
        emit failed(selectionError(m_source));
        return;
    }
    QProcessEnvironment environment;
    environment.insert("LC_ALL", "C");
    environment.insert("PATH", "/usr/bin");
    m_process->setProcessEnvironment(environment);
    m_process->setWorkingDirectory(installation.absolutePath());
    m_process->setStandardInputFile(QProcess::nullDevice());
    m_process->setStandardErrorFile(QProcess::nullDevice());
    m_timer.start(timeoutMs);
    // The selected Java is data only. Never invoke Java or JavaCheck.jar in this step.
    m_process->start(installation.absoluteFilePath("snowac-container"), { "--prism-preflight-v1", m_java }, QIODevice::ReadOnly);
}

void JavaPreflight::cancel()
{
    if (m_timer.isActive()) {
        m_cancelled = true;
        m_timer.stop();
        SupervisorStop::request(*m_process);
    }
}

void JavaPreflight::stop(const QString& reason)
{
    if (!m_failure.isEmpty() || m_cancelled)
        return;
    m_timer.stop();
    m_failure = reason;
    SupervisorStop::request(*m_process);
}

void JavaPreflight::finish(int code, QProcess::ExitStatus status)
{
    m_timer.stop();
    if (m_cancelled) {
        emit cancelled();
        return;
    }
    if (!m_failure.isEmpty() || status != QProcess::NormalExit) {
        emit failed(m_failure.isEmpty() ? checkFailed : m_failure);
        return;
    }
    if (code != 0) {
        emit failed(preflightError(code, m_source));
        return;
    }
    const auto reply = m_process->read(maxReply + 1);
    const auto result = QJsonDocument::fromJson(reply).object();
    const auto version = result.value("java_version").toString();
    const auto arch = result.value("arch").toString();
    const auto vendor = result.value("vendor").toString();
    static const QRegularExpression java21(R"(\A21(?:\.[0-9]{1,5}){0,3}\z)");
    if (reply.size() > maxReply || result.size() != 3 || !java21.match(version).hasMatch() || arch != "x86_64" ||
        vendor != "Eclipse Adoptium") {
        emit failed(invalidReply);
        return;
    }
    emit validated(m_java, version, arch, vendor);
}
}  // namespace SnowSession
