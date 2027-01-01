// SPDX-License-Identifier: GPL-3.0-only
#include <QApplication>
#include <QCheckBox>
#include <QCryptographicHash>
#include <QDialog>
#include <QFile>
#include <QFontDatabase>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMessageBox>
#include <QSignalSpy>
#include <QStyleFactory>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QUuid>
#include "Accounts.h"
#include "Window.h"

class Tests : public QObject {
    Q_OBJECT
   private slots:
    void initTestCase()
    {
        QApplication::setStyle("Fusion");
        if (QFontDatabase::families().contains("Geist"))
            QApplication::setFont(QFont("Geist"));
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, storage.path());
    }
    void policy()
    {
        QTemporaryDir dir;
        Profile p(dir.path());
        QVERIFY(Profile::validName("Snow_14"));
        QVERIFY(!Profile::validName("--arg"));
        QVERIFY(!Profile::validName("Foo\n"));
        QVERIFY(p.validate().isEmpty());
        for (QString name : { "random.jar", ".hidden", "fabric-api.jar" }) {
            QFile f(p.mods.filePath(name));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("untrusted");
            f.close();
            QVERIFY(!p.validate().isEmpty());
            QVERIFY(f.remove());
        }
        QVERIFY(QFile::link("/dev/null", p.mods.filePath("external.jar")));
        QVERIFY(!p.validate().isEmpty());
    }
    void storageRoundtrip()
    {
        QTemporaryDir dir;
        Library a(dir.path());
        QVERIFY(a.addAccount({ "SnowA", "Offline", {}, Library::fallback("SnowA") }));
        QVERIFY(!a.addAccount({ "Invalid name", "Offline", {}, QPixmap() }));
        a.instances.append({ QUuid::createUuid().toString(QUuid::Id128), "Test", "0.19.5", "grass", 4096, true, "software" });
        a.selected = 1;
        a.save();
        QDir().mkpath(a.folder() + "/saves");
        Library b(dir.path());
        QCOMPARE(b.current().memory, 4096);
        QCOMPARE(b.account().name, "SnowA");
        QVERIFY(b.eraseInstance(1));
        QCOMPARE(b.current().title, "Minecraft");
        QVERIFY(!b.eraseInstance(0));
        QVERIFY(!QDir(dir.path()).entryList({ "*.archived-*" }, QDir::Dirs).isEmpty());
    }
    void migration()
    {
        auto source = qEnvironmentVariable("SNOW_LEGACY_COPY");
        if (source.isEmpty())
            QSKIP("Defina SNOW_LEGACY_COPY para testar a migração de 4 mods.");
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir(dir.path()).mkdir("mods"));
        QVERIFY(QFile::copy(source + "/downloads.ini", dir.filePath("downloads.ini")));
        const auto names = QDir(source + "/mods").entryList({ "*.jar" }, QDir::Files | QDir::NoSymLinks);
        QCOMPARE(names.size(), 4);
        for (auto name : names)
            QVERIFY(QFile::copy(source + "/mods/" + name, dir.filePath("mods/" + name)));
        Profile p(dir.path());
        QVERIFY2(p.validate().isEmpty(), qPrintable(p.validate()));
        QCOMPARE(p.catalog.size(), 4);
        QCOMPARE(p.matching("P7dR8mSH", false), "fabric-api");
        QCOMPARE(p.matching("394468", true), "sodium");
        QVERIFY(!p.remove("fabric-api").isEmpty());
        Profile second(dir.path());
        QCOMPARE(second.inventory(), p.inventory());
        QFile modified(dir.filePath("mods/lithium.jar"));
        QVERIFY(modified.open(QIODevice::Append));
        modified.write("test");
        modified.close();
        QVERIFY(!second.validate().isEmpty());
        QVERIFY(modified.open(QIODevice::ReadOnly));
        auto changed = QCryptographicHash::hash(modified.readAll(), QCryptographicHash::Sha256);
        QSettings db(dir.filePath("downloads.ini"), QSettings::IniFormat);
        db.setValue("lithium/sha256", changed.toHex());
        db.sync();
        second.reload();
        QVERIFY(second.validate().contains("comprovante"));
    }
    void accounts()
    {
        if (qEnvironmentVariableIsEmpty("SNOWAC_MS_CLIENT_ID")) {
            Accounts ms(nullptr);
            ms.microsoft();
            QVERIFY(ms.findChild<QLabel*>()->text().contains("SNOWAC_MS_CLIENT_ID"));
        }
        if (qEnvironmentVariableIsEmpty("SNOWAC_ELY_CLIENT_ID")) {
            Accounts ely(nullptr);
            ely.ely();
            QVERIFY(ely.findChild<QLabel*>()->text().contains("SNOWAC_ELY_CLIENT_ID"));
        }
        QImage skin(64, 64, QImage::Format_ARGB32);
        skin.fill(Qt::transparent);
        skin.setPixelColor(8, 8, Qt::red);
        skin.setPixelColor(41, 8, Qt::green);
        auto face = Library::face(skin).toImage();
        QCOMPARE(face.pixelColor(0, 0), QColor(Qt::red));
        QCOMPARE(face.pixelColor(8, 0), QColor(Qt::green));
        QTemporaryDir dir;
        Window w(dir.path());
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        auto* accounts = w.findChild<QPushButton*>("accounts");
        QTimer::singleShot(60, &w, [&] {
            auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            QVERIFY(dialog);
            QTimer::singleShot(60, dialog, [] {
                auto* input = qobject_cast<QInputDialog*>(QApplication::activeModalWidget());
                QVERIFY(input);
                input->setTextValue("Test_01");
                input->accept();
            });
            dialog->findChild<QPushButton*>("addOffline")->click();
            dialog->findChild<QPushButton*>("primary")->click();
        });
        accounts->click();
        QCOMPARE(Library(dir.path()).account().name, "Test_01");
        QTimer::singleShot(60, &w, [&] {
            auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            QVERIFY(dialog);
            QTimer::singleShot(60, dialog, [] {
                auto* prompt = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
                QVERIFY(prompt);
                prompt->button(QMessageBox::Yes)->click();
            });
            dialog->findChild<QPushButton*>("deleteAccount")->click();
            dialog->accept();
        });
        accounts->click();
        QCOMPARE(Library(dir.path()).accounts.size(), 1);
    }
    void providers()
    {
        QTemporaryDir dir;
        Controller c(dir.path());
        QSignalSpy state(&c, &Controller::state);
        c.search("https://example.com/mod/file.jar", false);
        QCOMPARE(state.last().at(1).toBool(), true);
        if (qEnvironmentVariableIsEmpty("CURSEFORGE_API_KEY")) {
            c.search("Sodium", true);
            QVERIFY(state.last().at(0).toString().contains("CURSEFORGE_API_KEY"));
        }
        Project example{ "121", "test", {}, {}, {}, true };
        QJsonObject file{ { "id", 102 },
                          { "modId", 121 },
                          { "isAvailable", true },
                          { "releaseType", 1 },
                          { "gameVersions", QJsonArray{ "1.21.11", "Fabric" } },
                          { "hashes", QJsonArray{ QJsonObject{ { "algo", 1 }, { "value", QString(40, 'a') } } } },
                          { "downloadUrl", "https://edge.forgecdn.net/files/1/test.jar" } };
        auto choices = [&] { return Controller::parse(example, QJsonDocument(QJsonObject{ { "data", QJsonArray{ file } } }).toJson()); };
        QCOMPARE(choices().size(), 1);
        file["gameVersions"] = QJsonArray{ "1.21.11", "Forge" };
        QVERIFY(choices().isEmpty());
        file["gameVersions"] = QJsonArray{ "1.21.11", "Fabric" };
        file["downloadUrl"] = "https://invalid.example/test.jar";
        QVERIFY(choices().isEmpty());
    }
    void gui()
    {
        QTemporaryDir dir;
        Window w(dir.path());
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        auto click = [&](QString id) {
            auto* b = w.findChild<QPushButton*>(id);
            QVERIFY(b && b->isVisible() && b->isEnabled());
            QTest::mouseClick(b, Qt::LeftButton);
        };
        auto capture = [&](QString name) {
            QCoreApplication::processEvents();
            if (qEnvironmentVariableIsSet("SNOW_SHOTS"))
                QVERIFY(w.grab().save(qEnvironmentVariable("SNOW_SHOTS") + "/" + name + ".png"));
        };
        capture("home");
        QTimer::singleShot(100, &w, [&] {
            auto* d = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            QVERIFY(d);
            d->findChild<QLineEdit*>("instanceTitle")->setText("Horizonte");
            d->findChild<QComboBox*>("loader")->setCurrentIndex(1);
            d->findChild<QCheckBox*>("fullscreen")->click();
            d->findChild<QPushButton*>("primary")->click();
        });
        click("addInstance");
        auto* list = w.findChild<QListWidget*>("instances");
        QCOMPARE(list->count(), 2);
        QCOMPARE(list->currentRow(), 1);
        QVERIFY(Library(dir.path()).current().fullscreen);
        capture("profiles");
        list->setCurrentRow(0);
        click("tab2");
        capture("worlds");
        QTimer::singleShot(100, &w, [&] {
            auto* d = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            QVERIFY(d);
            if (qEnvironmentVariableIsSet("SNOW_SHOTS"))
                d->grab().save(qEnvironmentVariable("SNOW_SHOTS") + "/accounts.png");
            d->reject();
        });
        click("accounts");
        click("tab0");
        w.resize(945, 610);
        capture("compact");
        w.resize(1160, 730);
        QTimer::singleShot(100, &w, [&] {
            auto* d = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            QVERIFY(d);
            if (qEnvironmentVariableIsSet("SNOW_SHOTS"))
                d->grab().save(qEnvironmentVariable("SNOW_SHOTS") + "/settings.png");
            d->findChild<QComboBox*>("background")->setCurrentIndex(1);
            d->findChild<QPushButton*>("primary")->click();
        });
        click("settings");
        QCoreApplication::processEvents();
        QVERIFY(w.grab().toImage().pixelColor(574, 160).alpha() < 255);
        QTimer::singleShot(60, &w, [&] {
            auto* d = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            QVERIFY(d);
            d->findChild<QComboBox*>("background")->setCurrentIndex(0);
            d->findChild<QPushButton*>("primary")->click();
        });
        click("settings");
        auto* log = w.findChild<QPlainTextEdit*>();
        QVERIFY(log);
        click("tab3");
        QVERIFY(log->isVisible());
        log->window()->hide();
        if (!qEnvironmentVariableIsSet("SNOW_LIVE"))
            return;
        click("check");
        QVERIFY(log->isVisible());
        QTRY_VERIFY_WITH_TIMEOUT(log->toPlainText().contains("Verificação concluída."), 25000);
        QVERIFY(log->toPlainText().contains("cursor"));
        log->window()->hide();
        click("tab1");
        auto* query = w.findChild<QLineEdit*>("query");
        auto* results = w.findChild<QListWidget*>("results");
        auto* installed = w.findChild<QListWidget*>("installed");
        auto* versions = w.findChild<QComboBox*>("versions");
        auto* install = w.findChild<QPushButton*>("install");
        query->setText("Lithium");
        click("search");
        QTRY_VERIFY_WITH_TIMEOUT(versions->count() > 0, 25000);
        QCOMPARE(results->item(0)->text(), "Lithium");
        click("install");
        QTRY_VERIFY_WITH_TIMEOUT(installed->count() == 1, 30000);
        query->setText("https://modrinth.com/mod/fabric-api");
        click("search");
        QTRY_VERIFY_WITH_TIMEOUT(install->isEnabled(), 25000);
        QCOMPARE(results->item(0)->text(), "Fabric API");
        click("install");
        QTRY_VERIFY_WITH_TIMEOUT(installed->count() == 2, 30000);
        query->setText("Sodium");
        click("search");
        QTRY_VERIFY_WITH_TIMEOUT(install->isEnabled(), 25000);
        click("install");
        QTRY_VERIFY_WITH_TIMEOUT(installed->count() == 3, 30000);
        QTest::qWait(800);
        capture("mods");
        auto base = dir.filePath("fabric-1.21.11");
        Controller c(base);
        QVERIFY(c.profile.validate().isEmpty());
        QFile manifest(dir.filePath("list.json"));
        c.exportProfile(manifest.fileName());
        QVERIFY(manifest.open(QFile::ReadOnly));
        QCOMPARE(QJsonDocument::fromJson(manifest.readAll()).object()["mods"].toArray().size(), 3);
        click("update");
        QTRY_VERIFY_WITH_TIMEOUT(log->toPlainText().contains("já estão atualizados"), 30000);
        click("tab0");
        if (qEnvironmentVariableIsSet("SNOW_GAME")) {
            click("play");
            QVERIFY(log->isVisible());
            QTRY_VERIFY_WITH_TIMEOUT(log->toPlainText().contains("minecraft:textures/atlas/gui.png"), 90000);
            QVERIFY(log->toPlainText().contains("snowac_window"));
            QVERIFY(log->toPlainText().contains("sodium "));
            QVERIFY(log->toPlainText().contains("Ícone da janela aplicado."));
            QTest::qWait(2800);
            if (qEnvironmentVariableIsSet("SNOW_SHOTS"))
                log->window()->grab().save(qEnvironmentVariable("SNOW_SHOTS") + "/logs.png");
            click("play");
            QTRY_VERIFY_WITH_TIMEOUT(log->toPlainText().contains("Sessão encerrada."), 18000);
            log->window()->hide();
        }
        click("tab1");
        click("remove");
        QCOMPARE(installed->count(), 2);
        if (qEnvironmentVariableIsSet("SNOW_DEPS")) {
            query->setText("https://modrinth.com/mod/modmenu");
            click("search");
            QTRY_VERIFY_WITH_TIMEOUT(install->isEnabled(), 25000);
            click("install");
            QTRY_VERIFY_WITH_TIMEOUT(installed->count() >= 4, 60000);
            Profile checked(base);
            QVERIFY(checked.validate().isEmpty());
            QVERIFY(!checked.remove(checked.matching("P7dR8mSH", false)).isEmpty());
        }
    }

   private:
    QTemporaryDir storage;
};
QTEST_MAIN(Tests)
#include "Tests.moc"
