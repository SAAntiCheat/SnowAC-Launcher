// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QButtonGroup>
#include <QComboBox>
#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QWidget>
#include "Controller.h"
#include "Library.h"
namespace ui {
QLabel* label(QString text, QString style = {});
QPushButton* button(QString id, QString text, QString icon = {});
QWidget* panel(QString style = "glass");
QIcon glyph(QString type);
void clear(QLayout* layout);
}  // namespace ui
class Window : public QWidget {
   public:
    explicit Window(const QString& root);

   protected:
    void paintEvent(QPaintEvent*) override;
    void closeEvent(QCloseEvent*) override;

   private:
    Library library;
    Controller controller;
    QPushButton *play, *profileButton, *check, *add, *edit, *prefs, *install, *updateMods, *remove, *more, *openSite;
    QDialog* logDialog;
    QPlainTextEdit* console;
    QLabel *title, *build, *buildVersion, *avatar, *nickname, *sourceType, *notice, *stats, *modCount, *mem, *modHint, *version;
    QListWidget *instances, *results, *installed, *worlds;
    QStackedWidget* pages;
    QButtonGroup* nav;
    QComboBox *provider, *versions;
    QLineEdit* query;
    QList<Project> projects;
    QList<Release> releases;
    QPixmap scene, blur;
    QNetworkAccessManager images;
    QString background;
    int offset = 0;
    bool closing = false, loading = false;
    QWidget* makeSidebar();
    QWidget* makeHome();
    QWidget* makeMods();
    QWidget* makeWorlds();
    void makeLogs();
    void sync(QString message, bool error = false);
    void launch(bool test);
    void select(int index);
    void refresh();
    void search();
    void showAccounts();
    void settings(bool create);
    void applyBackground();
    void refreshInstall();
    void displayResults(QList<Project> hits);
};
