// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QDialog>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QTcpServer>
#include <functional>
#include "Library.h"
class QLabel;
class Accounts : public QDialog {
    Q_OBJECT
   public:
    explicit Accounts(QWidget* parent);
    void microsoft();
    void ely();
    Account resultAccount;

   private:
    using Callback = std::function<void(QJsonObject)>;
    QNetworkAccessManager http;
    QTcpServer server;
    QLabel* status;
    int delay = 5;
    QString device;
    void request(QString url, QByteArray body, Callback next, QByteArray bearer = {});
    void poll();
    void xbox(QString token);
    void finish(Account account, QUrl skin);
};
