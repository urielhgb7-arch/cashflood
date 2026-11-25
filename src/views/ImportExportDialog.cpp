/**
 * @file ImportExportDialog.cpp
 * @brief Implémentation du dialogue d'import/export CSV et JSON (B3).
 * @author Groupe 08
 */

#include "views/ImportExportDialog.h"

#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/ImportExportService.h"
#include "services/SettingsService.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTextEdit>
#include <QVBoxLayout>

ImportExportDialog::ImportExportDialog(AppContext &context, QWidget *parent)
    : QDialog(parent)
    , m_context(context)
{
    setWindowTitle(QStringLiteral("Import / Export (CSV & JSON)"));
    setMinimumSize(500, 380);

    auto *layout = new QVBoxLayout(this);

    auto *accRow = new QHBoxLayout();
    accRow->addWidget(new QLabel(QStringLiteral("Compte par défaut pour l'import CSV :"), this));
    m_accountCombo = new QComboBox(this);
    for (const Account &acc : m_context.accounts().findAll()) {
        m_accountCombo->addItem(acc.name, acc.id);
    }
    accRow->addWidget(m_accountCombo, 1);

    auto *btnRow = new QHBoxLayout();
    auto *expCsvBtn = new QPushButton(QStringLiteral("Exporter CSV"), this);
    auto *expJsonBtn = new QPushButton(QStringLiteral("Exporter JSON"), this);
    auto *impCsvBtn = new QPushButton(QStringLiteral("Importer CSV"), this);
    impCsvBtn->setProperty("primary", true);
    auto *impJsonBtn = new QPushButton(QStringLiteral("Importer JSON"), this);
    impJsonBtn->setProperty("primary", true);

    btnRow->addWidget(expCsvBtn);
    btnRow->addWidget(expJsonBtn);
    btnRow->addWidget(impCsvBtn);
    btnRow->addWidget(impJsonBtn);

    m_logEdit = new QTextEdit(this);
    m_logEdit->setReadOnly(true);
    m_logEdit->setPlaceholderText(QStringLiteral("Le compte-rendu d'import/export s'affichera ici..."));

    auto *closeButtons = new QDialogButtonBox(QDialogButtonBox::Close, this);

    layout->addLayout(accRow);
    layout->addLayout(btnRow);
    layout->addWidget(m_logEdit, 1);
    layout->addWidget(closeButtons);

    connect(expCsvBtn, &QPushButton::clicked, this, &ImportExportDialog::onExportCsv);
    connect(expJsonBtn, &QPushButton::clicked, this, &ImportExportDialog::onExportJson);
    connect(impCsvBtn, &QPushButton::clicked, this, &ImportExportDialog::onImportCsv);
    connect(impJsonBtn, &QPushButton::clicked, this, &ImportExportDialog::onImportJson);
    connect(closeButtons, &QDialogButtonBox::rejected, this, &QDialog::accept);
}

void ImportExportDialog::onExportCsv()
{
    const QString path = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("Exporter en CSV"),
        m_context.settings().lastDirectory() + QStringLiteral("/transactions.csv"),
        QStringLiteral("CSV (*.csv)"));
    if (path.isEmpty()) {
        return;
    }

    m_context.settings().setLastDirectory(QFileInfo(path).absolutePath());
    if (m_context.importExport().exportCsv(path)) {
        m_logEdit->append(QStringLiteral("Export CSV réussi : %1").arg(path));
        m_context.pushNotification(QStringLiteral("Export CSV terminé"),
                                   QFileInfo(path).fileName());
    } else {
        m_logEdit->append(QStringLiteral("Erreur export CSV : %1").arg(m_context.importExport().lastError()));
    }
}

void ImportExportDialog::onExportJson()
{
    const QString path = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("Exporter en JSON"),
        m_context.settings().lastDirectory() + QStringLiteral("/cashflood_export.json"),
        QStringLiteral("JSON (*.json)"));
    if (path.isEmpty()) {
        return;
    }

    m_context.settings().setLastDirectory(QFileInfo(path).absolutePath());
    if (m_context.importExport().exportJson(path)) {
        m_logEdit->append(QStringLiteral("Export JSON réussi : %1").arg(path));
        m_context.pushNotification(QStringLiteral("Export JSON terminé"),
                                   QFileInfo(path).fileName());
    } else {
        m_logEdit->append(QStringLiteral("Erreur export JSON : %1").arg(m_context.importExport().lastError()));
    }
}

void ImportExportDialog::onImportCsv()
{
    const QString path = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("Importer un fichier CSV"),
        m_context.settings().lastDirectory(),
        QStringLiteral("CSV (*.csv)"));
    if (path.isEmpty()) {
        return;
    }

    m_context.settings().setLastDirectory(QFileInfo(path).absolutePath());
    const int accountId = m_accountCombo->currentData().toInt();
    const ImportResult res = m_context.importExport().importCsv(path, accountId);

    m_logEdit->append(QStringLiteral("Import CSV (%1) : %2 importée(s), %3 ignorée(s).")
                          .arg(QFileInfo(path).fileName())
                          .arg(res.imported)
                          .arg(res.skipped));
    for (const QString &err : res.errors) {
        m_logEdit->append(QStringLiteral("  - ") + err);
    }
}

void ImportExportDialog::onImportJson()
{
    const QString path = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("Importer un fichier JSON"),
        m_context.settings().lastDirectory(),
        QStringLiteral("JSON (*.json)"));
    if (path.isEmpty()) {
        return;
    }

    m_context.settings().setLastDirectory(QFileInfo(path).absolutePath());
    const ImportResult res = m_context.importExport().importJson(path);

    m_logEdit->append(QStringLiteral("Import JSON (%1) : %2 importée(s), %3 ignorée(s).")
                          .arg(QFileInfo(path).fileName())
                          .arg(res.imported)
                          .arg(res.skipped));
    for (const QString &err : res.errors) {
        m_logEdit->append(QStringLiteral("  - ") + err);
    }
}
