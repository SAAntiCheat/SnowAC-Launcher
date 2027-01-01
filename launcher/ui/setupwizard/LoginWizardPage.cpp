#include "LoginWizardPage.h"
#include "minecraft/auth/AccountList.h"
#include "ui/dialogs/MSALoginDialog.h"
#include "ui_LoginWizardPage.h"

#include "Application.h"
#include "ui/dialogs/ChooseOfflineNameDialog.h"

LoginWizardPage::LoginWizardPage(QWidget* parent) : BaseWizardPage(parent), ui(new Ui::LoginWizardPage)
{
    ui->setupUi(this);
#ifdef Q_OS_LINUX
    auto* offline = new QPushButton(QCoreApplication::translate("AccountListPage", "Add &Offline"), this);
    offline->setObjectName("addOffline");
    ui->verticalLayout->insertWidget(ui->verticalLayout->indexOf(ui->pushButton), offline);
    connect(offline, &QPushButton::clicked, this, [this] {
        if (ChooseOfflineNameDialog::addOfflineProfile(this))
            wizard()->accept();
    });
    ui->pushButton->setEnabled(APPLICATION->capabilities().testFlag(Application::SupportsMSA));
    retranslate();
#endif
}

LoginWizardPage::~LoginWizardPage()
{
    delete ui;
}

void LoginWizardPage::initializePage() {}

bool LoginWizardPage::validatePage()
{
    return true;
}

void LoginWizardPage::retranslate()
{
    ui->retranslateUi(this);
#ifdef Q_OS_LINUX
    ui->label->setText(tr("Minecraft"));
    ui->label_2->setText(tr("Add an offline profile for local play or connect a Microsoft account."));
    findChild<QPushButton*>("addOffline")->setText(QCoreApplication::translate("AccountListPage", "Add &Offline"));
#endif
}

void LoginWizardPage::on_pushButton_clicked()
{
    wizard()->hide();
    auto account = MSALoginDialog::newAccount(nullptr);
    wizard()->show();
    if (account) {
        APPLICATION->accounts()->addAccount(account);
        APPLICATION->accounts()->setDefaultAccount(account);
        if (wizard()->currentId() == wizard()->pageIds().last()) {
            wizard()->accept();
        } else {
            wizard()->next();
        }
    }
}
