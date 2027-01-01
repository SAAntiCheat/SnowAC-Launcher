// SPDX-License-Identifier: GPL-3.0-only
#include "Accounts.h"
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QNetworkReply>
#include <QTcpSocket>
#include <QTimer>
#include <QUrlQuery>
#include <QUuid>
#include <QVBoxLayout>

namespace {
QByteArray form(const QList<QPair<QString, QString>>& fields)
{
    QByteArrayList pairs;
    for (auto [key, value] : fields)
        pairs.append(key.toUtf8() + "=" + QUrl::toPercentEncoding(value));
    return pairs.join('&');
}
QByteArray json(QJsonObject data)
{
    return QJsonDocument(data).toJson(QJsonDocument::Compact);
}
const QString ms = "https://login.microsoftonline.com/consumers/oauth2/v2.0/";
}  // namespace

Accounts::Accounts(QWidget* parent) : QDialog(parent)
{
    setWindowTitle("Conectar conta");
    setMinimumWidth(420);
    auto* l = new QVBoxLayout(this);
    status = new QLabel("Conectando…");
    status->setTextFormat(Qt::PlainText);
    status->setWordWrap(true);
    status->setTextInteractionFlags(Qt::TextSelectableByMouse);
    l->addWidget(status);
    auto* cancel = new QDialogButtonBox(QDialogButtonBox::Cancel);
    connect(cancel, &QDialogButtonBox::rejected, this, &QDialog::reject);
    l->addWidget(cancel);
    QTimer::singleShot(600000, this, &QDialog::reject);
}
void Accounts::request(QString url, QByteArray body, Callback next, QByteArray bearer)
{
    QNetworkRequest req{ QUrl(url) };
    req.setTransferTimeout(25000);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    req.setRawHeader("Accept", "application/json");
    if (req.url().host().endsWith(".xboxlive.com"))
        req.setRawHeader("x-xbl-contract-version", "1");
    if (!bearer.isEmpty())
        req.setRawHeader("Authorization", "Bearer " + bearer);
    if (!body.isEmpty())
        req.setRawHeader("Content-Type", body.startsWith('{') ? "application/json" : "application/x-www-form-urlencoded");
    auto* reply = body.isEmpty() ? http.get(req) : http.post(req, body);
    connect(reply, &QNetworkReply::finished, this, [this, reply, next] {
        reply->deleteLater();
        auto data = QJsonDocument::fromJson(reply->readAll()).object();
        auto error = data["error"].toString();
        if (reply->error() != QNetworkReply::NoError && error != "authorization_pending" && error != "slow_down") {
            status->setText("O provedor recusou a conexão em " + reply->url().host() + ". Confira a autorização do aplicativo e a conta.");
            return;
        }
        if (data.isEmpty()) {
            status->setText("Resposta de autenticação inválida.");
            return;
        }
        next(data);
    });
}

void Accounts::microsoft()
{
    const auto id = qEnvironmentVariable("SNOWAC_MS_CLIENT_ID");
    if (id.isEmpty()) {
        status->setText("Defina SNOWAC_MS_CLIENT_ID com o ID do aplicativo Microsoft habilitado para Minecraft e login por dispositivo.");
        return;
    }
    request(ms + "devicecode", form({ { "client_id", id }, { "scope", "XboxLive.SignIn XboxLive.offline_access" } }),
            [this](QJsonObject o) {
                device = o["device_code"].toString();
                delay = qMax(5, o["interval"].toInt());
                if (device.isEmpty()) {
                    status->setText("Código indisponível.");
                    return;
                }
                status->setText("Entre em microsoft.com/link e digite o código\n\n" + o["user_code"].toString() +
                                "\n\nAguardando confirmação no navegador…");
                QDesktopServices::openUrl(QUrl("https://www.microsoft.com/link"));
                QTimer::singleShot(delay * 1000, this, &Accounts::poll);
            });
}

void Accounts::poll()
{
    request(ms + "token",
            form({ { "client_id", qEnvironmentVariable("SNOWAC_MS_CLIENT_ID") },
                   { "grant_type", "urn:ietf:params:oauth:grant-type:device_code" },
                   { "device_code", device } }),
            [this](QJsonObject o) {
                if (o["error"] == "authorization_pending" || o["error"] == "slow_down") {
                    if (o["error"] == "slow_down")
                        delay += 5;
                    QTimer::singleShot(delay * 1000, this, &Accounts::poll);
                    return;
                }
                if (o["access_token"].toString().isEmpty()) {
                    status->setText("Confirmação indisponível.");
                    return;
                }
                status->setText("Lendo perfil Minecraft…");
                xbox(o["access_token"].toString());
            });
}

void Accounts::xbox(QString token)
{
    // Same provider sequence as Prism's XboxUserStep, XboxAuthorizationStep and LauncherLoginStep.
    auto xbl = json(
        { { "Properties", QJsonObject{ { "AuthMethod", "RPS" }, { "SiteName", "user.auth.xboxlive.com" }, { "RpsTicket", "d=" + token } } },
          { "RelyingParty", "http://auth.xboxlive.com" },
          { "TokenType", "JWT" } });
    request("https://user.auth.xboxlive.com/user/authenticate", xbl, [this](QJsonObject user) {
        auto xsts = json({ { "Properties", QJsonObject{ { "SandboxId", "RETAIL" }, { "UserTokens", QJsonArray{ user["Token"] } } } },
                           { "RelyingParty", "rp://api.minecraftservices.com/" },
                           { "TokenType", "JWT" } });
        request("https://xsts.auth.xboxlive.com/xsts/authorize", xsts, [this](QJsonObject x) {
            auto ids = x["DisplayClaims"].toObject()["xui"].toArray();
            if (ids.isEmpty()) {
                status->setText("Perfil Xbox ausente.");
                return;
            }
            auto ticket = "XBL3.0 x=" + ids.at(0).toObject()["uhs"].toString() + ";" + x["Token"].toString();
            request("https://api.minecraftservices.com/launcher/login", json({ { "xtoken", ticket }, { "platform", "PC_LAUNCHER" } }),
                    [this](QJsonObject mc) {
                        request(
                            "https://api.minecraftservices.com/minecraft/profile", {},
                            [this](QJsonObject p) {
                                auto skins = p["skins"].toArray();
                                QUrl url;
                                for (auto skin : skins)
                                    if (skin.toObject()["state"] == "ACTIVE")
                                        url = QUrl(skin.toObject()["url"].toString());
                                finish({ p["name"].toString(), "Microsoft", p["id"].toString(), {} }, url);
                            },
                            mc["access_token"].toString().toUtf8());
                    });
        });
    });
}
void Accounts::ely()
{
    auto id = qEnvironmentVariable("SNOWAC_ELY_CLIENT_ID");
    if (id.isEmpty() || qEnvironmentVariableIsEmpty("SNOWAC_ELY_SECRET")) {
        status->setText(
            "Configure SNOWAC_ELY_CLIENT_ID e SNOWAC_ELY_SECRET para o aplicativo Ely.by com retorno em http://127.0.0.1:42786/ely.");
        return;
    }
    if (!server.listen(QHostAddress::LocalHost, 42786)) {
        status->setText("A porta local 42786 está ocupada.");
        return;
    }
    const QString redirect = "http://127.0.0.1:42786/ely", nonce = QUuid::createUuid().toString(QUuid::Id128);
    connect(&server, &QTcpServer::newConnection, this, [=, this] {
        auto* socket = server.nextPendingConnection();
        socket->setReadBufferSize(8192);
        connect(socket, &QTcpSocket::readyRead, this, [=, this] {
            if (!socket->canReadLine() || !server.isListening())
                return;
            auto line = socket->readLine().split(' ');
            QUrl url = QUrl::fromEncoded(line.value(1));
            QUrlQuery q(url);
            auto code = q.queryItemValue("code", QUrl::FullyDecoded);
            if (line.value(0) != "GET" || url.path() != "/ely" || q.queryItemValue("state") != nonce || code.isEmpty()) {
                socket->disconnectFromHost();
                return;
            }
            server.close();
            socket->write(
                "HTTP/1.1 200 OK\r\nCache-Control: no-store\r\nContent-Type: text/plain\r\nConnection: close\r\n\r\nVolte ao SnowAC.");
            socket->disconnectFromHost();
            request("https://account.ely.by/api/oauth2/v1/token",
                    form({ { "client_id", id },
                           { "client_secret", qEnvironmentVariable("SNOWAC_ELY_SECRET") },
                           { "redirect_uri", redirect },
                           { "grant_type", "authorization_code" },
                           { "code", code } }),
                    [this](QJsonObject o) {
                        request(
                            "https://account.ely.by/api/account/v1/info", {},
                            [this](QJsonObject p) {
                                auto name = p["username"].toString();
                                finish({ name, "Ely.by", p["uuid"].toString(), {} },
                                       QUrl("https://skinsystem.ely.by/skins/" + name + ".png"));
                            },
                            o["access_token"].toString().toUtf8());
                    });
        });
    });
    status->setText("Autorize a leitura do perfil no navegador.");
    QDesktopServices::openUrl(QUrl("https://account.ely.by/oauth2/v1?" + form({ { "client_id", id },
                                                                                { "redirect_uri", redirect },
                                                                                { "response_type", "code" },
                                                                                { "scope", "account_info" },
                                                                                { "state", nonce } })));
}
void Accounts::finish(Account a, QUrl skin)
{
    if (!Profile::validName(a.name) || a.uuid.isEmpty()) {
        status->setText("Perfil incompatível.");
        return;
    }
    resultAccount = a;
    if (skin.scheme() != "https" || !QStringList{ "textures.minecraft.net", "skinsystem.ely.by" }.contains(skin.host()))
        return accept();
    QNetworkRequest req(skin);
    req.setTransferTimeout(12000);
    auto* reply = http.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        if (reply->bytesAvailable() <= 2 * 1024 * 1024)
            resultAccount.avatar = Library::face(QImage::fromData(reply->readAll(), "PNG"));
        accept();
    });
}
