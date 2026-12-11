/**
 * @file TransferDialog.cpp
 * @brief Implémentation du dialogue de transfert manuel et automatique entre comptes.
 * @author Groupe 08
 */

#include "views/TransferDialog.h"

#include "models/Account.h"
#include "models/Enums.h"
#include "models/RecurringTransfer.h"
#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/RecurrenceService.h"
#include "services/TransferService.h"
#include "utils/AppInfo.h"
#include "views/AmountStepperWidget.h"
#include "views/RichDateEdit.h"
#include "views/UiIcons.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QVariant>

namespace {

QString freqLabel(RecurrenceFrequency f)
{
    switch (f) {
    case RecurrenceFrequency::Daily:
        return QStringLiteral("Quotidien");
    case RecurrenceFrequency::Weekly:
        return QStringLiteral("Hebdomadaire");
    case RecurrenceFrequency::Monthly:
        return QStringLiteral("Mensuel");
    case RecurrenceFrequency::Yearly:
        return QStringLiteral("Annuel");
    }
    return QStringLiteral("Mensuel");
}

} // namespace

TransferDialog::TransferDialog(AppContext &context, QWidget *parent, int initialFromAccountId)
    : QDialog(parent)
    , m_context(context)
{
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setWindowTitle(QStringLiteral("Transfert entre comptes"));
    setWindowIcon(AppInfo::appIcon());
    setMinimumSize(680, 470);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 16);
    root->setSpacing(12);

    m_tabs = new QTabWidget(this);

    // === ONGLET 1 : VIREMENT IMMEDIAT + OPTION AUTOMATISATION ===
    auto *manualPage = new QWidget(m_tabs);
    auto *manLay = new QVBoxLayout(manualPage);
    manLay->setContentsMargins(16, 16, 16, 16);
    manLay->setSpacing(12);

    auto *boxesRow = new QHBoxLayout();
    boxesRow->setSpacing(12);

    auto *srcCard = new QFrame(manualPage);
    srcCard->setProperty("card", true);
    auto *srcLay = new QVBoxLayout(srcCard);
    srcLay->setContentsMargins(12, 10, 12, 10);
    srcLay->setSpacing(6);
    auto *srcTitle = new QLabel(QStringLiteral("COMPTE À DÉBITER (SOURCE)"), srcCard);
    srcTitle->setProperty("kpiTitle", true);
    m_fromCombo = new QComboBox(srcCard);
    m_fromAfterLabel = new QLabel(QStringLiteral("Solde après : 0 XOF"), srcCard);
    m_fromAfterLabel->setProperty("mono", true);
    srcLay->addWidget(srcTitle);
    srcLay->addWidget(m_fromCombo);
    srcLay->addWidget(m_fromAfterLabel);

    auto *swapBtn = new QPushButton(manualPage);
    swapBtn->setFixedSize(40, 40);
    swapBtn->setIcon(UiIcons::icon(UiIcons::Kind::Transfer, QColor(QStringLiteral("#11130C")), 18));
    swapBtn->setProperty("primary", true);
    swapBtn->setCursor(Qt::PointingHandCursor);
    swapBtn->setToolTip(QStringLiteral("Inverser le compte source et le compte destination"));

    auto *dstCard = new QFrame(manualPage);
    dstCard->setProperty("card", true);
    auto *dstLay = new QVBoxLayout(dstCard);
    dstLay->setContentsMargins(12, 10, 12, 10);
    dstLay->setSpacing(6);
    auto *dstTitle = new QLabel(QStringLiteral("COMPTE À CRÉDITER (DESTINATION)"), dstCard);
    dstTitle->setProperty("kpiTitle", true);
    m_toCombo = new QComboBox(dstCard);
    m_toAfterLabel = new QLabel(QStringLiteral("Solde après : 0 XOF"), dstCard);
    m_toAfterLabel->setProperty("mono", true);
    dstLay->addWidget(dstTitle);
    dstLay->addWidget(m_toCombo);
    dstLay->addWidget(m_toAfterLabel);

    boxesRow->addWidget(srcCard, 1);
    boxesRow->addWidget(swapBtn);
    boxesRow->addWidget(dstCard, 1);
    manLay->addLayout(boxesRow);

    const QList<Account> accounts = m_context.accounts().findAll();
    for (const Account &acc : accounts) {
        const qint64 bal = m_context.accounts().balanceOf(acc.id);
        const QString lbl = QStringLiteral("%1 (%2)").arg(acc.name, AppInfo::formatAmount(bal, acc.currency));
        m_fromCombo->addItem(lbl, acc.id);
        m_toCombo->addItem(lbl, acc.id);
    }
    if (initialFromAccountId > 0) {
        const int idx = m_fromCombo->findData(initialFromAccountId);
        if (idx >= 0) {
            m_fromCombo->setCurrentIndex(idx);
        }
    }
    if (m_toCombo->count() > 1) {
        m_toCombo->setCurrentIndex(m_fromCombo->currentIndex() == 0 ? 1 : 0);
    }

    auto *amtCard = new QFrame(manualPage);
    amtCard->setProperty("card", true);
    auto *amtLay = new QVBoxLayout(amtCard);
    amtLay->setContentsMargins(12, 10, 12, 10);
    amtLay->setSpacing(10);

    auto *amtRow = new QHBoxLayout();
    amtRow->setSpacing(8);
    m_amountStepper = new AmountStepperWidget(QStringLiteral("Montant"), 10000, false, amtCard);
    m_amountStepper->setRange(0, 1000000000);
    m_amountStepper->setValue(25000);

    auto *btn25 = new QPushButton(QStringLiteral("25%"), amtCard);
    auto *btn50 = new QPushButton(QStringLiteral("50%"), amtCard);
    auto *btn100 = new QPushButton(QStringLiteral("100%"), amtCard);
    for (QPushButton *b : {btn25, btn50, btn100}) {
        b->setProperty("segment", true);
        b->setCursor(Qt::PointingHandCursor);
    }

    amtRow->addWidget(m_amountStepper, 1);
    amtRow->addWidget(btn25);
    amtRow->addWidget(btn50);
    amtRow->addWidget(btn100);
    amtLay->addLayout(amtRow);

    auto *metaRow = new QHBoxLayout();
    metaRow->setSpacing(8);
    m_dateEdit = new RichDateEdit(QDate::currentDate(), amtCard);
    m_descEdit = new QLineEdit(amtCard);
    m_descEdit->setPlaceholderText(QStringLiteral("Motif (ex. Épargne mensuelle, Approvisionnement Mobile Money...)"));
    metaRow->addWidget(new QLabel(QStringLiteral("Date :"), amtCard));
    metaRow->addWidget(m_dateEdit);
    metaRow->addWidget(m_descEdit, 1);
    amtLay->addLayout(metaRow);

    auto *autoRow = new QHBoxLayout();
    autoRow->setSpacing(8);
    m_autoCheck = new QCheckBox(QStringLiteral("Automatiser ce transfert périodiquement :"), amtCard);
    m_freqCombo = new QComboBox(amtCard);
    m_freqCombo->addItem(QStringLiteral("Quotidien"), static_cast<int>(RecurrenceFrequency::Daily));
    m_freqCombo->addItem(QStringLiteral("Hebdomadaire"), static_cast<int>(RecurrenceFrequency::Weekly));
    m_freqCombo->addItem(QStringLiteral("Mensuel"), static_cast<int>(RecurrenceFrequency::Monthly));
    m_freqCombo->addItem(QStringLiteral("Annuel"), static_cast<int>(RecurrenceFrequency::Yearly));
    m_freqCombo->setCurrentIndex(2);
    m_freqCombo->setEnabled(false);

    m_hasEndCheck = new QCheckBox(QStringLiteral("Fin :"), amtCard);
    m_hasEndCheck->setEnabled(false);
    m_endDateEdit = new RichDateEdit(QDate::currentDate().addMonths(6), amtCard);
    m_endDateEdit->setEnabled(false);

    autoRow->addWidget(m_autoCheck);
    autoRow->addWidget(m_freqCombo);
    autoRow->addWidget(m_hasEndCheck);
    autoRow->addWidget(m_endDateEdit);
    autoRow->addStretch();
    amtLay->addLayout(autoRow);

    manLay->addWidget(amtCard);

    m_warningLabel = new QLabel(manualPage);
    m_warningLabel->setProperty("alertState", QStringLiteral("warn"));
    m_warningLabel->setVisible(false);
    manLay->addWidget(m_warningLabel);

    auto *btnRow = new QHBoxLayout();
    auto *cancelBtn = new QPushButton(QStringLiteral("Fermer"), manualPage);
    cancelBtn->setCursor(Qt::PointingHandCursor);
    m_confirmBtn = new QPushButton(QStringLiteral("Exécuter le transfert"), manualPage);
    m_confirmBtn->setProperty("primary", true);
    m_confirmBtn->setCursor(Qt::PointingHandCursor);
    btnRow->addStretch();
    btnRow->addWidget(cancelBtn);
    btnRow->addWidget(m_confirmBtn);
    manLay->addLayout(btnRow);

    // === ONGLET 2 : LISTE DES VIREMENTS AUTOMATIQUES ===
    auto *autoPage = new QWidget(m_tabs);
    auto *autoLay = new QVBoxLayout(autoPage);
    autoLay->setContentsMargins(14, 14, 14, 14);
    autoLay->setSpacing(10);

    auto *autoTop = new QHBoxLayout();
    auto *autoDesc = new QLabel(
        QStringLiteral("Virements programmés exécutés automatiquement à l'échéance (sous réserve du solde source)."),
        autoPage);
    autoDesc->setProperty("muted", true);
    auto *runDueBtn = new QPushButton(QStringLiteral("Exécuter les échéances dues"), autoPage);
    runDueBtn->setProperty("primary", true);
    runDueBtn->setCursor(Qt::PointingHandCursor);
    autoTop->addWidget(autoDesc, 1);
    autoTop->addWidget(runDueBtn);

    m_autoTable = new QTableWidget(0, 6, autoPage);
    m_autoTable->setHorizontalHeaderLabels({
        QStringLiteral("Source -> Destination"),
        QStringLiteral("Montant"),
        QStringLiteral("Fréquence"),
        QStringLiteral("Prochaine date"),
        QStringLiteral("Motif"),
        QStringLiteral("Statut")
    });
    m_autoTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_autoTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_autoTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_autoTable->verticalHeader()->setVisible(false);
    m_autoTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_autoTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);

    auto *autoActions = new QHBoxLayout();
    m_toggleAutoBtn = new QPushButton(QStringLiteral("Activer / Mettre en pause"), autoPage);
    m_deleteAutoBtn = new QPushButton(QStringLiteral("Supprimer"), autoPage);
    m_deleteAutoBtn->setProperty("danger", true);
    autoActions->addWidget(m_toggleAutoBtn);
    autoActions->addWidget(m_deleteAutoBtn);
    autoActions->addStretch();

    autoLay->addLayout(autoTop);
    autoLay->addWidget(m_autoTable, 1);
    autoLay->addLayout(autoActions);

    m_tabs->addTab(manualPage, QStringLiteral("Nouveau virement"));
    m_tabs->addTab(autoPage, QStringLiteral("Virements automatiques"));
    root->addWidget(m_tabs, 1);

    connect(swapBtn, &QPushButton::clicked, this, &TransferDialog::swapAccounts);
    connect(m_fromCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, &TransferDialog::updatePreview);
    connect(m_toCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, &TransferDialog::updatePreview);
    connect(m_amountStepper, &AmountStepperWidget::valueChanged, this, &TransferDialog::updatePreview);
    connect(btn25, &QPushButton::clicked, this, [this]() { applyFraction(0.25); });
    connect(btn50, &QPushButton::clicked, this, [this]() { applyFraction(0.50); });
    connect(btn100, &QPushButton::clicked, this, [this]() { applyFraction(1.0); });
    connect(m_autoCheck, &QCheckBox::toggled, this, [this](bool on) {
        m_freqCombo->setEnabled(on);
        m_hasEndCheck->setEnabled(on);
        m_endDateEdit->setEnabled(on && m_hasEndCheck->isChecked());
        m_confirmBtn->setText(on ? QStringLiteral("Exécuter et automatiser")
                                 : QStringLiteral("Exécuter le transfert"));
    });
    connect(m_hasEndCheck, &QCheckBox::toggled, this, [this](bool on) {
        m_endDateEdit->setEnabled(on && m_autoCheck->isChecked());
    });
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_confirmBtn, &QPushButton::clicked, this, &TransferDialog::onExecuteTransfer);
    connect(runDueBtn, &QPushButton::clicked, this, &TransferDialog::onRunDueAutoTransfers);
    connect(m_toggleAutoBtn, &QPushButton::clicked, this, &TransferDialog::onToggleSelectedAuto);
    connect(m_deleteAutoBtn, &QPushButton::clicked, this, &TransferDialog::onDeleteSelectedAuto);
    connect(&m_context.transfers(), &TransferService::transfersChanged, this, &TransferDialog::reloadAutoTransfers);

    updatePreview();
    reloadAutoTransfers();
}

void TransferDialog::swapAccounts()
{
    const int src = m_fromCombo->currentIndex();
    const int dst = m_toCombo->currentIndex();
    m_fromCombo->blockSignals(true);
    m_toCombo->blockSignals(true);
    m_fromCombo->setCurrentIndex(dst);
    m_toCombo->setCurrentIndex(src);
    m_fromCombo->blockSignals(false);
    m_toCombo->blockSignals(false);
    updatePreview();
}

void TransferDialog::applyFraction(double fraction)
{
    const int srcId = m_fromCombo->currentData().toInt();
    if (srcId <= 0) {
        return;
    }
    const qint64 bal = m_context.accounts().balanceOf(srcId);
    m_amountStepper->setValue(qMax<qint64>(0, qRound64(bal * fraction)));
}

void TransferDialog::updatePreview()
{
    const int srcId = m_fromCombo->currentData().toInt();
    const int dstId = m_toCombo->currentData().toInt();
    const qint64 amt = m_amountStepper->value();

    const qint64 srcBal = m_context.accounts().balanceOf(srcId);
    const qint64 dstBal = m_context.accounts().balanceOf(dstId);
    const qint64 srcAfter = srcBal - amt;
    const qint64 dstAfter = dstBal + amt;

    m_fromAfterLabel->setText(QStringLiteral("Solde après : %1").arg(AppInfo::formatAmount(srcAfter)));
    m_toAfterLabel->setText(QStringLiteral("Solde après : %1").arg(AppInfo::formatAmount(dstAfter)));

    if (m_fromCombo->count() < 2) {
        m_warningLabel->setText(QStringLiteral("Créez au moins deux comptes pour effectuer un virement."));
        m_warningLabel->setVisible(true);
        m_confirmBtn->setEnabled(false);
    } else if (srcId == dstId) {
        m_warningLabel->setText(QStringLiteral("Choisissez deux comptes différents (source et destination)."));
        m_warningLabel->setVisible(true);
        m_confirmBtn->setEnabled(false);
    } else if (amt <= 0) {
        m_warningLabel->setText(QStringLiteral("Saisissez un montant supérieur à 0."));
        m_warningLabel->setVisible(true);
        m_confirmBtn->setEnabled(false);
    } else if (srcAfter < 0) {
        m_warningLabel->setText(QStringLiteral("Solde insuffisant : un compte ne peut jamais passer en négatif."));
        m_warningLabel->setVisible(true);
        m_confirmBtn->setEnabled(false);
    } else {
        m_warningLabel->setVisible(false);
        m_confirmBtn->setEnabled(true);
    }
}

void TransferDialog::onExecuteTransfer()
{
    const int srcId = m_fromCombo->currentData().toInt();
    const int dstId = m_toCombo->currentData().toInt();
    const qint64 amt = m_amountStepper->value();
    const QDate date = m_dateEdit->date();
    const QString desc = m_descEdit->text().trimmed();

    if (!m_context.transfers().executeTransfer(srcId, dstId, amt, date, desc)) {
        QMessageBox::warning(this, QStringLiteral("Transfert refusé"), m_context.transfers().lastError());
        return;
    }

    if (m_autoCheck->isChecked()) {
        RecurringTransfer rule;
        rule.fromAccountId = srcId;
        rule.toAccountId = dstId;
        rule.amount = amt;
        rule.description = desc.isEmpty() ? QStringLiteral("Virement automatique") : desc;
        rule.frequency = static_cast<RecurrenceFrequency>(m_freqCombo->currentData().toInt());
        rule.nextDue = RecurrenceService::nextOccurrence(date, rule.frequency);
        if (m_hasEndCheck->isChecked()) {
            rule.endDate = m_endDateEdit->date();
        }
        rule.active = true;
        if (!m_context.transfers().createAutoTransfer(rule)) {
            QMessageBox::warning(this, QStringLiteral("Planification"), m_context.transfers().lastError());
        }
    }

    m_context.pushNotification(
        QStringLiteral("Transfert effectué"),
        QStringLiteral("Virement de %1 enregistré avec succès.").arg(AppInfo::formatAmount(amt)));
    accept();
}

void TransferDialog::reloadAutoTransfers()
{
    const QList<RecurringTransfer> list = m_context.transfers().findAllAutoTransfers();
    QHash<int, QString> accNames;
    for (const Account &a : m_context.accounts().findAll()) {
        accNames.insert(a.id, a.name);
    }

    m_autoTable->setRowCount(list.size());
    for (int r = 0; r < list.size(); ++r) {
        const RecurringTransfer &rt = list.at(r);
        auto *routeItem = new QTableWidgetItem(
            QStringLiteral("%1 -> %2").arg(accNames.value(rt.fromAccountId), accNames.value(rt.toAccountId)));
        routeItem->setData(Qt::UserRole, rt.id);
        m_autoTable->setItem(r, 0, routeItem);
        m_autoTable->setItem(r, 1, new QTableWidgetItem(AppInfo::formatAmount(rt.amount)));
        m_autoTable->setItem(r, 2, new QTableWidgetItem(freqLabel(rt.frequency)));
        m_autoTable->setItem(r, 3, new QTableWidgetItem(rt.nextDue.toString(QStringLiteral("dd/MM/yyyy"))));
        m_autoTable->setItem(r, 4, new QTableWidgetItem(rt.description));
        m_autoTable->setItem(r, 5, new QTableWidgetItem(rt.active ? QStringLiteral("Actif") : QStringLiteral("En pause")));
    }

    const bool hasRows = !list.isEmpty();
    m_toggleAutoBtn->setEnabled(hasRows);
    m_deleteAutoBtn->setEnabled(hasRows);
}

void TransferDialog::onToggleSelectedAuto()
{
    const int row = m_autoTable->currentRow();
    if (row < 0) {
        return;
    }
    const int id = m_autoTable->item(row, 0)->data(Qt::UserRole).toInt();
    for (RecurringTransfer rt : m_context.transfers().findAllAutoTransfers()) {
        if (rt.id == id) {
            rt.active = !rt.active;
            m_context.transfers().updateAutoTransfer(rt);
            break;
        }
    }
}

void TransferDialog::onDeleteSelectedAuto()
{
    const int row = m_autoTable->currentRow();
    if (row < 0) {
        return;
    }
    const int id = m_autoTable->item(row, 0)->data(Qt::UserRole).toInt();
    m_context.transfers().removeAutoTransfer(id);
}

void TransferDialog::onRunDueAutoTransfers()
{
    const int executed = m_context.transfers().generateDue(QDate::currentDate());
    QMessageBox::information(
        this,
        QStringLiteral("Virements automatiques"),
        QStringLiteral("%1 virement(s) automatique(s) exécuté(s).").arg(executed));
    updatePreview();
}
