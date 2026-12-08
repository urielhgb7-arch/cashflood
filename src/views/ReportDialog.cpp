/**
 * @file ReportDialog.cpp
 * @brief Implémentation du dialogue de génération de rapport PDF sur période et compte (B6).
 * @author Groupe 08
 */

#include "views/ReportDialog.h"

#include "models/Account.h"
#include "services/AccountService.h"
#include "services/ReportService.h"
#include "services/SettingsService.h"

#include <QDate>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

ReportDialog::ReportDialog(AppContext &context, QWidget *parent)
    : QDialog(parent)
    , m_context(context)
{
    setWindowTitle(QStringLiteral("Exporter un rapport financier PDF"));
    setMinimumWidth(420);

    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout();

    const QDate today = QDate::currentDate();
    m_fromEdit = new RichDateEdit(QDate(today.year(), today.month(), 1), this);
    m_toEdit = new RichDateEdit(QDate(today.year(), today.month(), today.daysInMonth()), this);
    connect(m_fromEdit, &RichDateEdit::weekRangeSelected, this, [this](const QDate &mon, const QDate &sun) {
        m_fromEdit->setDate(mon);
        m_toEdit->setDate(sun);
    });

    m_accountCombo = new QComboBox(this);
    m_accountCombo->addItem(QStringLiteral("Tous les comptes"), 0);
    for (const Account &acc : m_context.accounts().findAll()) {
        m_accountCombo->addItem(acc.name, acc.id);
    }

    form->addRow(QStringLiteral("Date de début :"), m_fromEdit);
    form->addRow(QStringLiteral("Date de fin :"), m_toEdit);
    form->addRow(QStringLiteral("Compte :"), m_accountCombo);

    auto *exportBtn = new QPushButton(QStringLiteral("Générer le PDF..."), this);
    exportBtn->setProperty("primary", true);
    exportBtn->setCursor(Qt::PointingHandCursor);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);

    layout->addLayout(form);
    layout->addWidget(exportBtn);
    layout->addWidget(buttons);

    connect(exportBtn, &QPushButton::clicked, this, &ReportDialog::onExportPdf);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::accept);
}

void ReportDialog::onExportPdf()
{
    const QDate from = m_fromEdit->date();
    const QDate to = m_toEdit->date();
    if (from > to) {
        QMessageBox::warning(this,
                             QStringLiteral("Période invalide"),
                             QStringLiteral("La date de début doit être antérieure ou égale à la date de fin."));
        return;
    }

    const int accountId = m_accountCombo->currentData().toInt();
    const QString accountLabel = (accountId > 0) ? m_accountCombo->currentText() : QString();
    const QString suggested = QStringLiteral("%1/rapport_%2_%3.pdf")
                                  .arg(m_context.settings().lastDirectory(),
                                       from.toString(QStringLiteral("yyyyMMdd")),
                                       to.toString(QStringLiteral("yyyyMMdd")));
    const QString path = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("Enregistrer le rapport PDF"),
        suggested,
        QStringLiteral("PDF (*.pdf)"));
    if (path.isEmpty()) {
        return;
    }

    m_context.settings().setLastDirectory(QFileInfo(path).absolutePath());
    if (m_context.reports().exportPeriodPdf(from, to, path, accountId, accountLabel)) {
        m_context.pushNotification(
            QStringLiteral("Rapport PDF généré"),
            QStringLiteral("Le fichier %1 est prêt dans %2.")
                .arg(QFileInfo(path).fileName(), QFileInfo(path).absolutePath()));
        QMessageBox::information(this,
                                 QStringLiteral("Rapport généré"),
                                 QStringLiteral("Le rapport PDF a été enregistré :\n%1").arg(path));
        accept();
    } else {
        QMessageBox::warning(this, QStringLiteral("Erreur PDF"), m_context.reports().lastError());
    }
}
