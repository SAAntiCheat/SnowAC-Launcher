// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QPixmap>
#include <QSettings>
#include "Profile.h"
struct Account {
    QString name, provider, uuid;
    QPixmap avatar;
};
class Library {
   public:
    explicit Library(QString root);
    QString root;
    QSettings settings;
    QList<Instance> instances;
    QList<Account> accounts;
    int selected = 0, player = 0;
    void save();
    bool addAccount(Account account);
    bool eraseInstance(int index);
    QString folder(int i) const;
    QString folder() const { return folder(selected); }
    Instance& current() { return instances[selected]; }
    Account account() const { return accounts.at(player); }
    static QPixmap face(const QImage& image);
    static QPixmap fallback(QString name);
};
