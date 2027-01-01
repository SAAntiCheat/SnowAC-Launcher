// SPDX-License-Identifier: GPL-3.0-only
#include <QCheckBox>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QImageReader>
#include <QInputDialog>
#include <QMessageBox>
#include <QNetworkReply>
#include <QSpinBox>
#include <QStandardPaths>
#include <QUuid>
#include "Accounts.h"
#include "Landscape.h"
#include "Window.h"

using namespace ui;
QWidget* Window::makeWorlds()
{
    auto* w = panel();
    auto* layout = new QVBoxLayout(w);
    layout->setContentsMargins(24, 22, 24, 22);
    auto* heading = new QHBoxLayout;
    heading->addWidget(label("Mundos locais", "font-size:24px;font-weight:650;"));
    heading->addStretch();
    auto* open = button("openWorlds", " Abrir pasta", "folder");
    heading->addWidget(open);
    connect(open, &QPushButton::clicked, this, [this] {
        QString path = library.folder() + "/saves";
        if (!QFileInfo(path).isSymLink() && QDir().mkpath(path))
            QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    });
    layout->addLayout(heading);
    worlds = new QListWidget;
    worlds->setIconSize({ 46, 46 });
    layout->addWidget(worlds);
    return w;
}

QWidget* Window::makeMods()
{
    auto* w = panel();
    auto* l = new QVBoxLayout(w);
    l->setContentsMargins(21, 18, 21, 18);
    l->setSpacing(13);
    auto* top = new QHBoxLayout;
    top->addWidget(label("Mods", "font-size:23px;font-weight:650;"));
    top->addStretch();
    auto* exportBtn = button("export", "Exportar lista");
    connect(exportBtn, &QPushButton::clicked, this,
            [this] { controller.exportProfile(QFileDialog::getSaveFileName(this, "Exportar perfil", "SnowAC.json", "JSON (*.json)")); });
    top->addWidget(exportBtn);
    updateMods = button("update", "Atualizar instalados");
    connect(updateMods, &QPushButton::clicked, &controller, &Controller::updateAll);
    top->addWidget(updateMods);
    l->addLayout(top);
    auto* bar = new QHBoxLayout;
    query = new QLineEdit;
    query->setObjectName("query");
    query->setPlaceholderText("Pesquisar mods ou colar o link do projeto…");
    query->setClearButtonEnabled(true);
    provider = new QComboBox;
    provider->setObjectName("source");
    provider->addItems({ "Modrinth", "CurseForge" });
    auto* go = button("search", " Buscar", "search");
    bar->addWidget(query, 1);
    bar->addWidget(provider);
    bar->addWidget(go);
    l->addLayout(bar);
    connect(query, &QLineEdit::returnPressed, this, &Window::search);
    connect(query, &QLineEdit::textEdited, this, [this] { more->setEnabled(false); });
    connect(go, &QPushButton::clicked, this, &Window::search);
    connect(provider, &QComboBox::activated, this, &Window::search);
    auto* lists = new QHBoxLayout;
    lists->setSpacing(16);
    auto* left = new QVBoxLayout;
    auto* right = new QVBoxLayout;
    left->addWidget(label("CATÁLOGO    /    FABRIC  1.21.11", "color:#bed7f2;font-size:11px;font-weight:600;"));
    right->addWidget(label("NESTA INSTÂNCIA", "color:#bed7f2;font-size:11px;font-weight:600;"));
    results = new QListWidget;
    results->setObjectName("results");
    results->setIconSize({ 34, 34 });
    installed = new QListWidget;
    installed->setObjectName("installed");
    for (auto* list : { results, installed }) {
        list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        list->setTextElideMode(Qt::ElideRight);
        list->setSpacing(1);
    }
    left->addWidget(results, 1);
    right->addWidget(installed, 1);
    more = button("more", "Mais resultados");
    left->addWidget(more);
    remove = button("remove", "Remover selecionado");
    right->addWidget(remove);
    connect(remove, &QPushButton::clicked, this, [this] {
        int i = installed->currentRow();
        if (i >= 0 && i < controller.profile.catalog.size())
            controller.remove(controller.profile.catalog.at(i).id);
    });
    connect(more, &QPushButton::clicked, this, [this] {
        offset += 16;
        more->setEnabled(false);
        controller.search(query->text(), provider->currentIndex() == 1, offset);
    });
    lists->addLayout(left, 3);
    lists->addLayout(right, 2);
    l->addLayout(lists, 1);
    auto* actions = new QHBoxLayout;
    versions = new QComboBox;
    versions->setObjectName("versions");
    versions->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    versions->setPlaceholderText("Versão estável");
    openSite = button("site", "Ver no site");
    install = button("install", "Instalar");
    install->setEnabled(false);
    connect(versions, &QComboBox::currentIndexChanged, this, [this] { refreshInstall(); });
    connect(installed, &QListWidget::itemDoubleClicked, this, [this] {
        int i = installed->currentRow();
        if (i < 0 || i >= controller.profile.catalog.size())
            return;
        auto m = controller.profile.catalog.at(i);
        provider->setCurrentIndex(m.provider == "CurseForge");
        query->setText(m.site.isEmpty() ? m.title : m.site.toString());
        search();
    });
    connect(openSite, &QPushButton::clicked, this, [this] {
        int i = results->currentRow();
        if (i >= 0 && i < projects.size())
            QDesktopServices::openUrl(projects[i].site);
    });
    connect(install, &QPushButton::clicked, this, [this] {
        int i = versions->currentIndex();
        if (i >= 0 && i < releases.size())
            controller.install(releases.at(i));
    });
    connect(results, &QListWidget::currentRowChanged, this, [this](int i) {
        versions->clear();
        releases.clear();
        install->setEnabled(false);
        openSite->setEnabled(i >= 0);
        if (i < 0 || i >= projects.size())
            return;
        controller.versions(projects.at(i));
    });
    connect(&controller, &Controller::results, this, &Window::displayResults);
    connect(&controller, &Controller::releases, this, [this](QList<Release> list) {
        releases = list;
        versions->clear();
        for (auto& r : list)
            versions->addItem(r.mod.version);
        if (!list.isEmpty())
            versions->setCurrentIndex(0);
        refreshInstall();
    });
    actions->addWidget(versions, 1);
    actions->addWidget(openSite);
    actions->addWidget(install);
    l->addLayout(actions);
    modHint = label("Versões estáveis e dependências obrigatórias. Apenas downloads do catálogo.", "font-size:12px;color:#c2d8f4;");
    l->addWidget(modHint);
    return w;
}

void Window::refreshInstall()
{
    const int idx = versions->currentIndex();
    bool present = false, same = false;
    if (idx >= 0 && idx < releases.size()) {
        auto release = releases.at(idx);
        for (auto mod : controller.profile.catalog)
            if (mod.id == release.mod.id) {
                present = true;
                same = mod.release == release.mod.release;
                break;
            }
    }
    install->setText(same ? "Instalado" : present ? "Trocar versão" : "Instalar");
    install->setEnabled(!same && !controller.busy() && idx >= 0 && idx < releases.size());
}
void Window::search()
{
    if (controller.busy())
        return;
    if (query->text().contains("modrinth.com/mod/"))
        provider->setCurrentIndex(0);
    if (query->text().contains("curseforge.com/minecraft/mc-mods/"))
        provider->setCurrentIndex(1);
    offset = 0;
    projects.clear();
    results->clear();
    more->setEnabled(false);
    controller.search(query->text(), provider->currentIndex() == 1);
}

void Window::displayResults(QList<Project> hits)
{
    if (!offset) {
        results->clear();
        projects.clear();
    }
    for (auto hit : hits) {
        int i = projects.size();
        projects.append(hit);
        auto* item = new QListWidgetItem(block("crystal"), hit.title, results);
        item->setToolTip(Qt::convertFromPlainText(hit.summary));
        item->setSizeHint({ 220, 48 });
        if (!QStringList{ "cdn.modrinth.com", "media.forgecdn.net", "mediafilez.forgecdn.net" }.contains(hit.icon.host()) ||
            hit.icon.scheme() != "https")
            continue;
        QNetworkRequest req(hit.icon);
        req.setTransferTimeout(10000);
        req.setRawHeader("User-Agent", "SnowAnticheat/SnowAC-Launcher/0.2");
        auto* reply = images.get(req);
        connect(reply, &QNetworkReply::finished, this, [this, reply, i, hit] {
            reply->deleteLater();
            if (i >= projects.size() || projects.at(i).icon != hit.icon || reply->bytesAvailable() > 2 * 1024 * 1024)
                return;
            QPixmap icon;
            if (icon.loadFromData(reply->readAll()))
                results->item(i)->setIcon(icon);
        });
    }
    more->setEnabled(hits.size() >= 16 && !query->text().startsWith("https://"));
    if (!offset && !projects.isEmpty())
        results->setCurrentRow(0);
}

void Window::showAccounts()
{
    QDialog d(this);
    d.setWindowTitle("Contas");
    d.resize(520, 415);
    auto* l = new QVBoxLayout(&d);
    l->setContentsMargins(22, 22, 22, 22);
    l->setSpacing(13);
    l->addWidget(label("Contas do Minecraft", "font-size:23px;font-weight:650;"));
    l->addWidget(label("O Container usa o nome local e mantém a sessão sem rede.", "color:#bed6ef;font-size:13px;"));
    auto* list = new QListWidget;
    list->setObjectName("accountList");
    list->setIconSize({ 36, 36 });
    l->addWidget(list);
    auto reload = [&] {
        list->clear();
        for (auto a : library.accounts)
            new QListWidgetItem(a.avatar, a.name + "    ·    " + a.provider, list);
        list->setCurrentRow(library.player);
    };
    reload();
    auto* row = new QHBoxLayout;
    for (auto text : QStringList{ "Offline", "Microsoft", "Ely.by" }) {
        auto* b = button("add" + text, "+ " + text);
        row->addWidget(b);
        connect(b, &QPushButton::clicked, &d, [&, text] {
            Account a;
            if (text == "Offline") {
                bool ok = false;
                a.name = QInputDialog::getText(&d, "Conta offline", "Nome de 3 a 16 letras ASCII, números ou _", QLineEdit::Normal, {}, &ok)
                             .trimmed();
                if (!ok)
                    return;
                a.provider = text;
            } else {
                Accounts login(&d);
                if (text == "Microsoft")
                    login.microsoft();
                else
                    login.ely();
                if (login.exec() != QDialog::Accepted)
                    return;
                a = login.resultAccount;
            }
            if (!library.addAccount(a)) {
                QMessageBox::warning(&d, "Nome inválido", "Use 3 a 16 letras ASCII, números ou _.");
                return;
            }
            reload();
            refresh();
        });
    }
    l->addLayout(row);
    auto* actions = new QHBoxLayout;
    auto* skin = button("skin", "Escolher skin");
    skin->setToolTip("Usar o rosto de uma skin PNG no launcher");
    auto* del = button("deleteAccount", "Excluir");
    auto* apply = button("primary", "Usar conta");
    actions->addWidget(skin);
    actions->addWidget(del);
    actions->addStretch();
    actions->addWidget(apply);
    l->addLayout(actions);
    connect(skin, &QPushButton::clicked, &d, [&] {
        int i = list->currentRow();
        if (i < 0)
            return;
        auto file = QFileDialog::getOpenFileName(&d, "Usar o rosto da skin no launcher", {}, "Skin PNG (*.png)");
        if (file.isEmpty())
            return;
        auto face = Library::face(QImage(file, "PNG"));
        if (face.isNull()) {
            QMessageBox::warning(&d, "Skin inválida", "Selecione uma skin 64 × 64 ou 64 × 32.");
            return;
        }
        library.accounts[i].avatar = face;
        library.player = i;
        library.save();
        reload();
        refresh();
    });
    connect(del, &QPushButton::clicked, &d, [&] {
        int i = list->currentRow();
        if (i < 0)
            return;
        if (library.accounts.size() < 2) {
            QMessageBox::information(&d, "Contas", "Crie outra conta antes de remover a última.");
            return;
        }
        if (QMessageBox::question(&d, "Remover conta", "Remover " + library.accounts.at(i).name + " deste launcher?") != QMessageBox::Yes)
            return;
        library.accounts.removeAt(i);
        library.player = 0;
        library.save();
        reload();
        refresh();
    });
    connect(apply, &QPushButton::clicked, &d, &QDialog::accept);
    connect(list, &QListWidget::itemDoubleClicked, &d, &QDialog::accept);
    if (d.exec() == QDialog::Accepted && list->currentRow() >= 0) {
        library.player = list->currentRow();
        library.save();
        refresh();
    }
}

void Window::settings(bool create)
{
    auto in = create ? Instance{ QUuid::createUuid().toString(QUuid::Id128), "", "0.20.1", "grass" } : library.current();
    QDialog d(this);
    d.setWindowTitle(create ? "Nova instância" : "Opções do launcher");
    d.setMinimumWidth(510);
    auto* l = new QVBoxLayout(&d);
    l->setContentsMargins(24, 22, 24, 22);
    l->setSpacing(16);
    l->addWidget(label(create ? "Criar instância" : "Instância e aparência", "font-size:23px;font-weight:650;"));
    auto* form = new QFormLayout;
    form->setHorizontalSpacing(20);
    form->setVerticalSpacing(10);
    auto* name = new QLineEdit(in.title);
    name->setObjectName("instanceTitle");
    name->setMaxLength(40);
    name->setPlaceholderText("Nome da instância");
    form->addRow("Nome", name);
    auto* icon = new QComboBox;
    icon->setIconSize({ 28, 28 });
    for (auto [key, title] :
         QList<QPair<QString, QString>>{ { "snow", "Neve" }, { "grass", "Grama" }, { "crystal", "Cristal" }, { "ember", "Brasa" } })
        icon->addItem(block(key), title, key);
    icon->setCurrentIndex(qMax(0, icon->findData(in.icon)));
    form->addRow("Ícone", icon);
    auto* version = new QComboBox;
    version->setObjectName("loader");
    for (QString v : { "0.20.1", "0.19.5" })
        version->addItem("1.21.11   ·   Fabric " + v, v);
    version->setCurrentIndex(version->findData(in.loader));
    form->addRow("Minecraft", version);
    auto* mem = new QSpinBox;
    mem->setRange(1024, 8192);
    mem->setSingleStep(512);
    mem->setSuffix(" MiB");
    mem->setValue(in.memory);
    form->addRow("Memória da JVM", mem);
    auto* gpu = new QComboBox;
    gpu->addItem("Automático", "");
    gpu->addItem("NVIDIA", "nvidia");
    gpu->addItem("Software", "software");
    gpu->setCurrentIndex(qMax(0, gpu->findData(in.graphics)));
    form->addRow("Renderização", gpu);
    auto* fullscreen = new QCheckBox("Iniciar em tela cheia");
    fullscreen->setObjectName("fullscreen");
    fullscreen->setChecked(in.fullscreen);
    form->addRow("Janela", fullscreen);
    auto* bg = new QComboBox;
    bg->setObjectName("background");
    bg->addItem("Paisagem em blocos", "blocks");
    bg->addItem("Transparente · Área de trabalho", "transparent");
    bg->addItem("Montanhas", "alpine");
    bg->addItem("Azul escuro", "solid");
    bg->addItem("Imagem personalizada", "image");
    bg->setCurrentIndex(bg->findData(background));
    form->addRow("Fundo do launcher", bg);
    auto* pick = button("choose", "Escolher imagem…");
    pick->setVisible(background == "image");
    form->addRow("", pick);
    QString path = library.settings.value("wallpaper").toString();
    connect(bg, &QComboBox::currentIndexChanged, &d, [&] { pick->setVisible(bg->currentData() == "image"); });
    connect(pick, &QPushButton::clicked, &d, [&] {
        QString file = QFileDialog::getOpenFileName(&d, "Papel de parede", {}, "Imagens (*.png *.jpg *.jpeg *.webp)");
        if (!file.isEmpty() && QImageReader(file).canRead())
            path = file;
    });
    l->addLayout(form);
    auto* actions = new QHBoxLayout;
    if (!create) {
        auto* del = button("deleteInstance", "Excluir instância");
        del->setEnabled(library.instances.size() > 1);
        actions->addWidget(del);
        connect(del, &QPushButton::clicked, &d, [&] {
            if (QMessageBox::question(&d, "Excluir instância", "Remover a instância da lista e arquivar a pasta com os mundos?") !=
                QMessageBox::Yes)
                return;
            if (!library.eraseInstance(library.selected)) {
                QMessageBox::warning(&d, "Falha", "Não foi possível arquivar a pasta.");
                return;
            }
            select(library.selected);
            d.reject();
        });
    }
    actions->addStretch();
    auto* cancel = button("cancel", "Cancelar");
    auto* save = button("primary", create ? "Criar" : "Salvar");
    actions->addWidget(cancel);
    actions->addWidget(save);
    l->addLayout(actions);
    connect(cancel, &QPushButton::clicked, &d, &QDialog::reject);
    connect(save, &QPushButton::clicked, &d, [&] {
        if (name->text().trimmed().isEmpty()) {
            name->setFocus();
            return;
        }
        if (bg->currentData() == "image" && !QFileInfo::exists(path)) {
            QMessageBox::warning(&d, "Imagem", "Escolha uma imagem disponível.");
            return;
        }
        d.accept();
    });
    save->setDefault(true);
    if (d.exec() != QDialog::Accepted)
        return;
    in.title = name->text().trimmed();
    in.loader = version->currentData().toString();
    in.icon = icon->currentData().toString();
    in.memory = mem->value();
    in.graphics = gpu->currentData().toString();
    in.fullscreen = fullscreen->isChecked();
    if (create) {
        library.instances.append(in);
        library.selected = library.instances.size() - 1;
    } else
        library.current() = in;
    library.settings.setValue("background", bg->currentData());
    library.settings.setValue("wallpaper", path);
    applyBackground();
    select(library.selected);
}
