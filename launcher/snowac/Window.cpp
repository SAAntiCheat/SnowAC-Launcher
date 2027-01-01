// SPDX-License-Identifier: GPL-3.0-only
#include "Window.h"
#include <QCloseEvent>
#include <QDateTime>
#include <QDesktopServices>
#include <QFileDialog>
#include <QPainter>
#include <QPainterPath>
#include <QScrollBar>
#include <QShortcut>
#include <QTextBlock>
#include <QTimer>
#include "Landscape.h"

namespace ui {
QLabel* label(QString text, QString style)
{
    auto* w = new QLabel(text);
    w->setTextFormat(Qt::PlainText);
    if (!style.isEmpty())
        w->setStyleSheet(style);
    return w;
}
QIcon glyph(QString type)
{
    QPixmap pix(48, 48);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.scale(2, 2);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(QColor("#e2f0ff"), 1.75, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    if (type == "play") {
        p.setBrush(Qt::white);
        p.drawPolygon(QPolygon{ { 6, 4 }, { 20, 12 }, { 6, 20 } });
    }
    if (type == "stop") {
        p.setBrush(Qt::white);
        p.drawRoundedRect(5, 5, 14, 14, 2, 2);
    }
    if (type == "home")
        p.drawPolyline(
            QPolygon{ { 3, 10 }, { 12, 3 }, { 21, 10 }, { 21, 21 }, { 15, 21 }, { 15, 14 }, { 9, 14 }, { 9, 21 }, { 3, 21 }, { 3, 10 } });
    if (type == "mods")
        for (int x : { 3, 14 })
            for (int y : { 3, 14 })
                p.drawRoundedRect(x, y, 7, 7, 1, 1);
    if (type == "world") {
        p.drawEllipse(2, 2, 20, 20);
        p.drawEllipse(8, 2, 8, 20);
        p.drawLine(2, 12, 22, 12);
    }
    if (type == "log") {
        p.drawRoundedRect(2, 4, 20, 16, 3, 3);
        p.drawPolyline(QPolygon{ { 6, 9 }, { 9, 12 }, { 6, 15 } });
        p.drawLine(12, 15, 17, 15);
    }
    if (type == "folder")
        p.drawPolyline(QPolygon{ { 2, 5 }, { 10, 5 }, { 13, 8 }, { 22, 8 }, { 22, 20 }, { 2, 20 }, { 2, 5 } });
    if (type == "add") {
        p.drawLine(5, 12, 19, 12);
        p.drawLine(12, 5, 12, 19);
    }
    if (type == "settings") {
        for (int y : { 5, 12, 19 }) {
            p.drawLine(3, y, 21, y);
            p.setBrush(QColor("#264365"));
            p.drawEllipse(QPoint(y == 12 ? 8 : 16, y), 2, 2);
        }
    }
    if (type == "down")
        p.drawPolyline(QPolygon{ { 6, 10 }, { 12, 16 }, { 18, 10 } });
    if (type == "edit") {
        p.drawPolyline(QPolygon{ { 4, 16 }, { 16, 4 }, { 20, 8 }, { 8, 20 }, { 4, 20 }, { 4, 16 } });
        p.drawLine(14, 6, 18, 10);
    }
    if (type == "search") {
        p.drawEllipse(3, 3, 13, 13);
        p.drawLine(14, 14, 21, 21);
    }
    return QIcon(pix);
}
QPushButton* button(QString id, QString text, QString icon)
{
    auto* b = new QPushButton(text);
    b->setObjectName(id);
    b->setMinimumHeight(37);
    b->setCursor(Qt::PointingHandCursor);
    if (!icon.isEmpty()) {
        b->setIcon(glyph(icon));
        b->setIconSize({ 18, 18 });
    }
    if (text.isEmpty())
        b->setFixedWidth(41);
    return b;
}
QWidget* panel(QString style)
{
    auto* w = new QWidget;
    w->setObjectName(style);
    w->setAttribute(Qt::WA_StyledBackground);
    return w;
}
}  // namespace ui

using namespace ui;
Window::Window(const QString& root) : library(root), controller(library.folder())
{
    setAttribute(Qt::WA_TranslucentBackground);
    setWindowTitle("SnowAC Launcher");
    setWindowIcon(brand());
    resize(1160, 730);
    setMinimumSize(945, 610);
    setStyleSheet(R"(
        QWidget {color:#f1f6ff;font-size:14px;background:transparent;}
        QDialog, QMessageBox, QMenu, QComboBox QAbstractItemView, QToolTip {background-color:#12243e;color:#f3f7ff;}
        QWidget#side {background:rgba(7,17,36,203);border-right:1px solid rgba(206,225,255,32);}
        QWidget#glass {border:1px solid rgba(218,236,255,45);border-radius:20px;background:rgba(13,30,56,178);}
        QWidget#strip {border:1px solid rgba(220,239,255,40);border-radius:14px;background:rgba(14,31,53,140);}
        QPushButton,QComboBox,QLineEdit,QSpinBox {border-radius:10px;padding:0 12px;min-height:36px;font-weight:550;background:rgba(189,221,255,22);border:1px solid rgba(230,244,255,30);}
        QPushButton#accounts {min-height:63px;padding:0;}
        QPushButton#play {min-height:52px;}
        QPushButton#editInstance, QPushButton#folder {min-height:51px;}
        QPushButton:hover, QComboBox:hover {background:rgba(171,210,255,56);}
        QPushButton:checked,QPushButton#primary,QPushButton#install {background:#3072d7;border-color:#6297e5;}
        QPushButton#play {font-size:18px; font-weight:650; border:1px solid #8abbff;border-radius:14px;background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #498eff,stop:1 #235bd6);}
        QPushButton#play:hover,QPushButton#install:hover,QPushButton#primary:hover {background:#528df4;}
        QPushButton[nav="true"] {border:0;background:transparent;font-weight:550;color:#c4d6ef;padding:0 14px;}
        QPushButton[nav="true"]:hover {background:rgba(226,237,255,20);}
        QPushButton[nav="true"]:checked {background:rgba(184,218,255,45);color:white;}
        QPushButton:disabled,QLineEdit:disabled,QComboBox:disabled {color:#92a2bc;background:rgba(100,127,159,40);border:1px solid rgba(189,222,255,30);}
        QLineEdit:focus {border-color:#80b8ff;}
        QListWidget {background:transparent;border:0;outline:0; padding:0px;}
        QListWidget::item {padding:7px;border-radius:11px;border:1px solid transparent;}
        QListWidget::item:hover {background:rgba(197,224,255,16);}
        QListWidget::item:selected {background:rgba(96,157,255,36);border-color:rgba(144,193,255,86);}
        QScrollBar:vertical {width:7px;background:transparent;}
        QScrollBar::handle:vertical {background:#5d7696;border-radius:3px;min-height:22px;}
        QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;}
        QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:transparent;}
        QPlainTextEdit {background:#081423;font:13px monospace;padding:10px;border-radius:12px;}
        QCheckBox {spacing:9px;}
        QCheckBox::indicator {width:16px;height:16px;border:1px solid #91aed1;border-radius:5px;background:#203654;}
        QCheckBox::indicator:hover {border-color:white;}
        QCheckBox::indicator:checked {background:#66afff;border:2px solid #c6e2ff;width:14px;height:14px;}
        QComboBox QAbstractItemView {selection-background-color:#336ba2;}
    )");
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(makeSidebar());
    auto* main = new QVBoxLayout;
    main->setContentsMargins(34, 27, 34, 17);
    main->setSpacing(18);
    layout->addLayout(main, 1);
    auto* top = new QHBoxLayout;
    auto* strip = panel("strip");
    auto* tabs = new QHBoxLayout(strip);
    tabs->setContentsMargins(5, 5, 5, 5);
    tabs->setSpacing(3);
    nav = new QButtonGroup(this);
    const QStringList text = { "Início", "Mods", "Mundos", "Logs" }, icons = { "home", "mods", "world", "log" };
    for (int i = 0; i < 4; i++) {
        auto* b = button("tab" + QString::number(i), " " + text[i], icons[i]);
        b->setProperty("nav", true);
        b->setCheckable(i < 3);
        b->setChecked(!i);
        nav->addButton(b, i);
        tabs->addWidget(b);
    }
    top->addWidget(strip);
    top->addStretch();
    prefs = button("settings", "", "settings");
    prefs->setToolTip("Opções do launcher e da instância");
    prefs->setFixedSize(46, 46);
    top->addWidget(prefs);
    main->addLayout(top);
    pages = new QStackedWidget;
    pages->addWidget(makeHome());
    pages->addWidget(makeMods());
    pages->addWidget(makeWorlds());
    main->addWidget(pages, 1);
    auto* foot = new QHBoxLayout;
    notice = label("");
    notice->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    foot->addWidget(notice, 1);
    foot->addWidget(label("SnowAC Container   ·   Proteção parcial", "color:#afc2de;font-size:12px;"));
    main->addLayout(foot);
    makeLogs();
    connect(nav, &QButtonGroup::idClicked, this, [this](int i) {
        if (i == 3) {
            logDialog->show();
            logDialog->raise();
            return;
        }
        pages->setCurrentIndex(i);
        refresh();
        update();
        if (i == 1 && projects.isEmpty() && !controller.busy())
            search();
    });
    connect(prefs, &QPushButton::clicked, this, [this] { settings(false); });
    connect(&controller, &Controller::state, this, &Window::sync);
    connect(&controller, &Controller::log, console, &QPlainTextEdit::appendPlainText);
    connect(instances, &QListWidget::currentRowChanged, this, &Window::select);
    new QShortcut(QKeySequence::New, this, [this] {
        if (!controller.busy() && !loading)
            settings(true);
    });
    new QShortcut(QKeySequence::Find, this, [this] {
        nav->button(1)->click();
        query->setFocus();
    });
    applyBackground();
    select(library.selected);
}

QWidget* Window::makeSidebar()
{
    auto* side = panel("side");
    side->setFixedWidth(236);
    auto* col = new QVBoxLayout(side);
    col->setContentsMargins(17, 27, 17, 22);
    col->setSpacing(12);
    auto* titlebar = new QHBoxLayout;
    auto* logo = label("");
    logo->setPixmap(brand().scaled(46, 46, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    titlebar->addWidget(logo);
    titlebar->addSpacing(4);
    titlebar->addWidget(label("SnowAC", "font-size:25px;font-weight:700;letter-spacing:-1px;"));
    titlebar->addStretch();
    col->addLayout(titlebar);
    col->addSpacing(16);
    auto* heading = new QHBoxLayout;
    heading->addWidget(label("  INSTÂNCIAS", "font-weight:650;font-size:11px;letter-spacing:1px;color:#a1b4ce;"));
    heading->addStretch();
    add = button("addInstance", "", "add");
    add->setToolTip("Criar instância (Ctrl+N)");
    connect(add, &QPushButton::clicked, this, [this] { settings(true); });
    heading->addWidget(add);
    col->addLayout(heading);
    instances = new QListWidget;
    instances->setObjectName("instances");
    instances->setSpacing(2);
    instances->setIconSize({ 35, 35 });
    instances->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    col->addWidget(instances, 1);
    connect(instances, &QListWidget::itemDoubleClicked, this, [this] {
        if (!controller.busy())
            launch(false);
    });
    check = button("check", " Verificar ambiente", "search");
    check->setFlat(true);
    connect(check, &QPushButton::clicked, this, [this] { launch(true); });
    col->addWidget(check);
    profileButton = button("accounts", " ");
    profileButton->setFixedHeight(65);
    profileButton->setToolTip("Gerenciar contas");
    auto* row = new QHBoxLayout(profileButton);
    row->setContentsMargins(11, 8, 10, 8);
    row->setSpacing(11);
    avatar = label("");
    avatar->setFixedSize(36, 36);
    auto* names = new QVBoxLayout;
    names->setSpacing(1);
    nickname = label("", "font-size:14px;font-weight:650;");
    nickname->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    sourceType = label("", "font-size:12px;color:#adc2df;");
    names->addWidget(nickname);
    names->addWidget(sourceType);
    row->addWidget(avatar);
    row->addLayout(names, 1);
    auto* arrow = label("");
    arrow->setPixmap(glyph("down").pixmap(16, 16));
    row->addWidget(arrow);
    connect(profileButton, &QPushButton::clicked, this, &Window::showAccounts);
    col->addWidget(profileButton);
    return side;
}

QWidget* Window::makeHome()
{
    auto* w = new QWidget;
    auto* col = new QVBoxLayout(w);
    col->setContentsMargins(0, 0, 0, 0);
    col->setSpacing(0);
    col->addStretch(4);
    auto* over = new QHBoxLayout;
    build = label("");
    over->addWidget(build);
    over->addSpacing(6);
    over->addWidget(label("JAVA EDITION", "font-size:12px;font-weight:650;color:#c6e5ff;letter-spacing:2px;"));
    over->addStretch();
    col->addLayout(over);
    col->addSpacing(8);
    title = label("", "font-size:61px;font-weight:700;letter-spacing:-2px;");
    title->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    col->addWidget(title);
    col->addSpacing(5);
    stats = label("", "font-size:15px;color:#d0e4fe;");
    col->addWidget(stats);
    col->addSpacing(26);
    auto* actions = new QHBoxLayout;
    actions->setSpacing(10);
    play = button("play", "  Jogar", "play");
    play->setIconSize({ 20, 20 });
    play->setFixedSize(172, 54);
    connect(play, &QPushButton::clicked, this, [this] {
        if (controller.running())
            controller.stop();
        else
            launch(false);
    });
    actions->addWidget(play);
    edit = button("editInstance", "", "edit");
    edit->setToolTip("Editar instância");
    edit->setFixedSize(53, 53);
    connect(edit, &QPushButton::clicked, this, [this] { settings(false); });
    actions->addWidget(edit);
    auto* folder = button("folder", "", "folder");
    folder->setToolTip("Abrir pasta da instância");
    folder->setFixedSize(53, 53);
    connect(folder, &QPushButton::clicked, this, [this] { QDesktopServices::openUrl(QUrl::fromLocalFile(library.folder())); });
    actions->addWidget(folder);
    actions->addStretch();
    col->addLayout(actions);
    col->addStretch(6);
    auto* panelBox = panel();
    auto* details = new QHBoxLayout(panelBox);
    details->setContentsMargins(24, 20, 24, 20);
    auto field = [&](QString k, QLabel*& value) {
        auto* l = new QVBoxLayout;
        l->setSpacing(6);
        l->addWidget(label(k, "color:#b3c7e3;font-size:13px;"));
        value = label("", "font-size:16px;font-weight:620;");
        l->addWidget(value);
        details->addLayout(l, 1);
    };
    field("Minecraft", version);
    field("Carregador", buildVersion);
    field("Memória", mem);
    field("Mods instalados", modCount);
    auto* browse = button("browse", " Ver mods", "mods");
    connect(browse, &QPushButton::clicked, this, [this] { nav->button(1)->click(); });
    details->addWidget(browse);
    col->addWidget(panelBox);
    return w;
}

void Window::makeLogs()
{
    logDialog = new QDialog(this, Qt::Window);
    logDialog->setWindowTitle("SnowAC  ·  Registro da sessão");
    logDialog->resize(830, 470);
    auto* layout = new QVBoxLayout(logDialog);
    auto* bar = new QHBoxLayout;
    bar->addWidget(label("Console", "font-size:21px;font-weight:650;"));
    bar->addStretch();
    auto* copy = button("saveLog", "Salvar log");
    bar->addWidget(copy);
    connect(copy, &QPushButton::clicked, this, [this] {
        auto path = QFileDialog::getSaveFileName(logDialog, "Salvar log", "snowac.log", "Logs (*.log)");
        if (path.isEmpty())
            return;
        QFile f(path);
        if (f.open(QFile::WriteOnly | QFile::Text))
            f.write(console->toPlainText().toUtf8());
    });
    layout->addLayout(bar);
    console = new QPlainTextEdit;
    console->setReadOnly(true);
    console->setMaximumBlockCount(2500);
    console->setPlaceholderText("O log da próxima sessão aparecerá aqui.");
    layout->addWidget(console);
}

void Window::launch(bool test)
{
    if (controller.busy() || loading)
        return;
    console->clear();
    console->appendPlainText(library.current().title + "  ·  Minecraft 1.21.11  ·  Fabric " + library.current().loader + "  ·  Java 21");
    console->appendPlainText(test ? "Iniciando diagnóstico…" : "Abrindo instância local…");
    logDialog->show();
    logDialog->raise();
    loading = true;
    sync("Preparando…");
    QTimer::singleShot(130, this, [this, test] {
        loading = false;
        if (!closing)
            controller.start(library.account().name, test);
    });
}

void Window::select(int index)
{
    if (index < 0 || controller.busy() || loading)
        return;
    library.selected = index;
    library.save();
    controller.select(library.folder(), library.current());
    query->clear();
    projects.clear();
    results->clear();
    releases.clear();
    versions->clear();
    auto error = controller.profile.validate();
    sync(error.isEmpty() ? "Disponível para jogar offline" : error, !error.isEmpty());
    if (pages->currentIndex() == 1)
        search();
}
void Window::refresh()
{
    QSignalBlocker lock(instances);
    instances->clear();
    for (auto in : library.instances) {
        auto* item = new QListWidgetItem(block(in.icon), in.title + "\n1.21.11", instances);
        item->setSizeHint({ 180, 57 });
        item->setToolTip(in.title + " · Fabric " + in.loader);
    }
    instances->setCurrentRow(library.selected);
    auto user = library.account();
    avatar->setPixmap(user.avatar.scaled(36, 36));
    nickname->setText(nickname->fontMetrics().elidedText(user.name, Qt::ElideRight, 95));
    sourceType->setText(user.provider);
    auto in = library.current();
    build->setPixmap(block(in.icon).scaled(29, 29, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    title->setText(title->fontMetrics().elidedText(in.title, Qt::ElideRight, qMax(520, width() - 370)));
    stats->setText("Um jogador    ·    " + user.name + "    ·    Mundos locais");
    version->setText("1.21.11");
    buildVersion->setText("Fabric " + in.loader);
    mem->setText(QString::number(in.memory / 1024.0, 'g', 3) + " GB");
    modCount->setText(QString::number(controller.profile.catalog.size()));
    QSignalBlocker hold(installed);
    auto selected = installed->currentRow();
    installed->clear();
    for (auto mod : controller.profile.catalog) {
        auto* row = new QListWidgetItem(mod.title + "\n" + mod.version, installed);
        row->setToolTip(mod.provider + "  ·  " + mod.version);
    }
    if (installed->count())
        installed->setCurrentRow(qBound(0, selected, installed->count() - 1));
    worlds->clear();
    auto folder = QDir(library.folder() + "/saves");
    for (auto info : folder.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks, QDir::Time)) {
        auto path = info.absoluteFilePath();
        if (!QFileInfo::exists(path + "/level.dat"))
            continue;
        auto icon = QFileInfo::exists(path + "/icon.png") ? QIcon(path + "/icon.png") : QIcon(block(in.icon));
        new QListWidgetItem(icon, info.fileName() + "\n" + info.lastModified().toString("dd/MM/yyyy  HH:mm"), worlds);
    }
    if (!worlds->count())
        new QListWidgetItem("Crie um mundo no jogo para vê-lo aqui.", worlds);
}

void Window::sync(QString message, bool error)
{
    bool busy = controller.busy() || loading;
    for (auto* b : { prefs, profileButton, edit, add, check, updateMods, remove })
        b->setEnabled(!busy);
    instances->setEnabled(!busy);
    pages->widget(1)->setEnabled(!busy);
    remove->setEnabled(!busy && !controller.profile.catalog.isEmpty());
    play->setEnabled(!busy || controller.running());
    play->setText(controller.running() ? "  Encerrar" : "  Jogar");
    play->setIcon(glyph(controller.running() ? "stop" : "play"));
    if (!busy)
        refresh();
    refreshInstall();
    notice->setText("●   " + message);
    notice->setToolTip(message);
    notice->setStyleSheet(error ? "font-size:13px;color:#ffbba8;" : "font-size:13px;color:#c7defa;");
    console->appendPlainText(message);
    if (closing && !busy)
        close();
}
void Window::closeEvent(QCloseEvent* event)
{
    closing = true;
    if (controller.running()) {
        event->ignore();
        controller.stop();
    } else
        event->accept();
}

void Window::applyBackground()
{
    background = library.settings.value("background", "blocks").toString();
    scene = {};
    update();
}
void Window::paintEvent(QPaintEvent*)
{
    auto ratio = devicePixelRatioF();
    if (scene.isNull() || scene.size() != size() * ratio || scene.devicePixelRatio() != ratio) {
        if (background == "blocks")
            scene = winter(size(), ratio);
        else if (background == "alpine")
            scene = landscape(size(), ratio);
        else {
            scene = QPixmap(size() * ratio);
            scene.setDevicePixelRatio(ratio);
            scene.fill(background == "transparent" ? QColor(6, 18, 39, 108) : QColor("#0e2038"));
            QPainter p(&scene);
            if (background == "image") {
                QPixmap picture(library.settings.value("wallpaper").toString());
                if (!picture.isNull()) {
                    auto img = picture.scaled(scene.size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
                    img.setDevicePixelRatio(ratio);
                    p.drawPixmap((QSizeF(size()) - img.deviceIndependentSize()).width() / 2,
                                 (QSizeF(size()) - img.deviceIndependentSize()).height() / 2, img);
                    p.fillRect(rect(), QColor(5, 17, 38, 108));
                }
            }
        }
        blur = scene.scaled(size() / 22, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }
    QPainter p(this);
    p.setCompositionMode(QPainter::CompositionMode_Source);
    p.drawPixmap(0, 0, scene);
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    for (auto id : { "glass", "strip", "side" })
        for (auto* card : findChildren<QWidget*>(id)) {
            if (!card->isVisible())
                continue;
            QRectF bounds(card->mapTo(this, QPoint()), card->size());
            QPainterPath shape;
            int radius = card->objectName() == "side" ? 0 : 18;
            shape.addRoundedRect(bounds, radius, radius);
            p.save();
            p.setClipPath(shape);
            p.drawPixmap(rect(), blur);
            p.restore();
        }
}
