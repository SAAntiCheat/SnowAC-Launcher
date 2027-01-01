// SPDX-License-Identifier: GPL-3.0-only
#include <QApplication>
#include <QFontDatabase>
#include <QLockFile>
#include <QMessageBox>
#include <QStandardPaths>
#include <QStyleFactory>
#include "Window.h"
int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    app.setApplicationName("SnowAC");
    app.setStyle("Fusion");
    if (QFontDatabase::families().contains("Geist"))
        app.setFont(QFont("Geist"));
    const auto root = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(root);
    QLockFile lock(root + "/session.lock");
    if (!lock.tryLock(0)) {
        QMessageBox::warning(nullptr, "SnowAC", "Perfil indisponível ou já aberto.");
        return 1;
    }
    Window window(root);
    window.show();
    return app.exec();
}
