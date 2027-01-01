// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QStringList>
#include "modplatform/packwiz/Packwiz.h"

class JavaVersion;
class MinecraftInstance;
class QDir;

namespace SnowSession {
#ifdef Q_OS_LINUX
qint64 javaProcess(qint64 supervisor);
void applyProcessorCount(QStringList& args, const JavaVersion& java, int processors, int available);
#endif
bool catalogUrl(ModPlatform::ResourceProvider provider, const QUrl& url);
bool catalogDownload(const Packwiz::V1::Mod& mod, const QUrl& url);
bool recordDownload(const Packwiz::V1::Mod& mod, const QUrl& url);
QString inventory(const QDir& folder, QStringList& arguments);
// Return a user-facing error or append the container's arguments.
QString prepare(MinecraftInstance& instance, const QString& java, QStringList& arguments);
}  // namespace SnowSession
