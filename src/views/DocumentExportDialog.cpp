/**
 * @file DocumentExportDialog.cpp
 * @brief Implémentation du centre de génération d'états (PDF sur plage & compte, CSV, JSON).
 * @author Groupe 08
 */

#include "views/DocumentExportDialog.h"

#include "models/Account.h"
#include "models/TransactionFilter.h"
#include "services/AccountService.h"
#include "services/ImportExportService.h"
#include "services/ReportService.h"
#include "services/SettingsService.h"
#include "views/ImportExportDialog.h"

#include <QDate>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QVBoxLayout>

DocumentExportDialog::DocumentExportDialog(AppContext &context, QWidget *parent)
    : QDialog(parent)
    , m_context(context)
{
    setWindowTitle(QStringLiteral("Générer un document ou un export"));
    setMinimumWidth(620);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 16);
    root->setSpacing(12);

    auto *headRow = new QHBoxLayout();
    auto *headCol = new QVBoxLayout();
    headCol->setSpacing(2);
    auto *title = new QLabel(QStringLiteral("Générer un état financier ou un export"), this);
    title->setProperty("sectionTitle", true);
    auto *sub = new QLabel(
        QStringLiteral("Définissez votre période (début et fin), le compte concerné puis le format souhaité."),
        this);
    sub->setProperty("muted", true);
    sub->setWordWrap(true);
    headCol->addWidget(title);
    headCol->addWidget(sub);

    auto *topCloseBtn = new QPushButton(QStringLiteral("Fermer (Échap)"), this);
    topCloseBtn->setCursor(Qt::PointingHandCursor);
    connect(topCloseBtn, &QPushButton::clicked, this, &QDialog::reject);

    headRow->addLayout(headCol, 1);
    headRow->addWidget(topCloseBtn, 0, Qt::AlignTop);
    root->addLayout(headRow);

    // Carte 1 : Rapport PDF sur période et compte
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

    auto *pdfControls = new QWidget(this);
    auto *pdfCtrlLayout = new QVBoxLayout(pdfControls);
    pdfCtrlLayout->setContentsMargins(0, 4, 0, 0);
    pdfCtrlLayout->setSpacing(6);

    auto *datesRow = new QHBoxLayout();
    datesRow->setSpacing(8);
    auto *fromLbl = new QLabel(QStringLiteral("Début :"), pdfControls);
    fromLbl->setProperty("muted", true);
    auto *toLbl = new QLabel(QStringLiteral("Fin :"), pdfControls);
    toLbl->setProperty("muted", true);
    datesRow->addWidget(fromLbl);
    datesRow->addWidget(m_fromEdit);
    datesRow->addWidget(toLbl);
    datesRow->addWidget(m_toEdit);
    datesRow->addStretch();

    auto *accRow = new QHBoxLayout();
    accRow->setSpacing(8);
    auto *accLbl = new QLabel(QStringLiteral("Compte :"), pdfControls);
    accLbl->setProperty("muted", true);
    accRow->addWidget(accLbl);
    accRow->addWidget(m_accountCombo, 1);

    pdfCtrlLayout->addLayout(datesRow);
    pdfCtrlLayout->addLayout(accRow);

    QPushButton *pdfBtn = nullptr;
    root->addWidget(buildFormatCard(
        QStringLiteral("PDF"),
        QStringLiteral("#D4F026"),
        UiIcons::Kind::Document,
        QStringLiteral("Rapport financier PDF"),
        QStringLiteral("Bilan sur la période choisie : revenus, dépenses, solde net, catégories et budgets."),
        pdfControls,
        QStringLiteral("Générer PDF..."),
        true,
        &pdfBtn));

    // Carte 2 : Export CSV
    m_csvScopeCombo = new QComboBox(this);
    m_csvScopeCombo->addItem(QStringLiteral("Toutes les opérations"), 0);
    m_csvScopeCombo->addItem(QStringLiteral("Selon la période et le compte choisis ci-dessus"), 1);
    auto *csvControls = new QWidget(this);
    auto *csvCtrlLayout = new QHBoxLayout(csvControls);
    csvCtrlLayout->setContentsMargins(0, 4, 0, 0);
    csvCtrlLayout->setSpacing(8);
    auto *csvScopeLbl = new QLabel(QStringLiteral("Périmètre :"), csvControls);
    csvScopeLbl->setProperty("muted", true);
    csvCtrlLayout->addWidget(csvScopeLbl);
    csvCtrlLayout->addWidget(m_csvScopeCombo, 1);

    QPushButton *csvBtn = nullptr;
    root->addWidget(buildFormatCard(
        QStringLiteral("CSV"),
        QStringLiteral("#15803D"),
        UiIcons::Kind::Transactions,
        QStringLiteral("Relevé des transactions CSV"),
        QStringLiteral("Tableau UTF-8 séparé par point-virgule compatible Excel et LibreOffice Calc."),
        csvControls,
        QStringLiteral("Exporter CSV..."),
        false,
        &csvBtn));

    // Carte 3 : Sauvegarde JSON
    QPushButton *jsonBtn = nullptr;
    root->addWidget(buildFormatCard(
        QStringLiteral("JSON"),
        QStringLiteral("#2563EB"),
        UiIcons::Kind::Folder,
        QStringLiteral("Sauvegarde complète JSON"),
        QStringLiteral("Archive structurée complète : comptes, catégories, transactions, budgets et récurrences."),
        nullptr,
        QStringLiteral("Exporter JSON..."),
        false,
        &jsonBtn));

    m_statusLabel = new QLabel(QString(), this);
    m_statusLabel->setWordWrap(true);
    m_statusLabel->setVisible(false);
    root->addWidget(m_statusLabel);

    auto *footRow = new QHBoxLayout();
    auto *importBtn = new QPushButton(QStringLiteral("Importer CSV / JSON..."), this);
    importBtn->setCursor(Qt::PointingHandCursor);
    auto *exitBtn = new QPushButton(QStringLiteral("Sortir"), this);
    exitBtn->setCursor(Qt::PointingHandCursor);
    footRow->addWidget(importBtn);
    footRow->addStretch();
    footRow->addWidget(exitBtn);
    root->addLayout(footRow);

    connect(pdfBtn, &QPushButton::clicked, this, &DocumentExportDialog::onGeneratePdf);
    connect(csvBtn, &QPushButton::clicked, this, &DocumentExportDialog::onGenerateCsv);
    connect(jsonBtn, &QPushButton::clicked, this, &DocumentExportDialog::onGenerateJson);
    connect(importBtn, &QPushButton::clicked, this, &DocumentExportDialog::onOpenImport);
    connect(exitBtn, &QPushButton::clicked, this, &QDialog::accept);
}

QFrame *DocumentExportDialog::buildFormatCard(const QString &badge,
                                              const QString &accentHex,
                                              UiIcons::Kind iconKind,
                                              const QString &title,
                                              const QString &description,
                                              QWidget *controlsWidget,
                                              const QString &actionText,
                                              bool primaryAction,
                                              QPushButton **actionButtonOut)
{
    auto *card = new QFrame(this);
    card->setProperty("card", true);
    auto *row = new QHBoxLayout(card);
    row->setContentsMargins(14, 12, 14, 12);
    row->setSpacing(12);

    const QColor accent(accentHex);
    const QColor glyphColor = (accent.lightness() > 160)
                                  ? QColor(QStringLiteral("#0E1102"))
                                  : QColor(QStringLiteral("#F3F5EE"));

    auto *iconBox = new QLabel(card);
    iconBox->setFixedSize(42, 42);
    iconBox->setAlignment(Qt::AlignCenter);
    iconBox->setPixmap(UiIcons::icon(iconKind, glyphColor, 20).pixmap(20, 20));
    iconBox->setStyleSheet(
        QStringLiteral("background-color: %1; border-radius: 10px;").arg(accentHex));

    auto *center = new QVBoxLayout();
    center->setSpacing(4);

    auto *titleRow = new QHBoxLayout();
    titleRow->setSpacing(8);
    auto *titleLbl = new QLabel(title, card);
    titleLbl->setStyleSheet(QStringLiteral("font-weight: 700; font-size: 13px;"));
    auto *badgeLbl = new QLabel(badge, card);
    badgeLbl->setProperty("mono", true);
    badgeLbl->setStyleSheet(
        QStringLiteral("background-color: %1; color: %2; padding: 2px 7px; border-radius: 6px; "
                       "font-size: 10px; font-weight: 700;")
            .arg(accentHex, glyphColor.name()));
    titleRow->addWidget(titleLbl);
    titleRow->addWidget(badgeLbl);
    titleRow->addStretch();

    auto *descLbl = new QLabel(description, card);
    descLbl->setProperty("muted", true);
    descLbl->setWordWrap(true);

    center->addLayout(titleRow);
    center->addWidget(descLbl);
    if (controlsWidget != nullptr) {
        center->addWidget(controlsWidget);
    }

    auto *btn = new QPushButton(actionText, card);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setMinimumWidth(134);
    if (primaryAction) {
        btn->setProperty("primary", true);
    }

    row->addWidget(iconBox, 0, Qt::AlignTop);
    row->addLayout(center, 1);
    row->addWidget(btn, 0, Qt::AlignVCenter);

    if (actionButtonOut != nullptr) {
        *actionButtonOut = btn;
    }
    return card;
}

void DocumentExportDialog::setStatusMessage(const QString &text, bool isError)
{
    m_statusLabel->setText(text);
    m_statusLabel->setStyleSheet(
        isError ? QStringLiteral("color: #DC2626; font-weight: 600;")
                : QStringLiteral("color: #15803D; font-weight: 600;"));
    m_statusLabel->setVisible(!text.isEmpty());
}

void DocumentExportDialog::onGeneratePdf()
{
    const QDate from = m_fromEdit->date();
    const QDate to = m_toEdit->date();
    if (from > to) {
        setStatusMessage(QStringLiteral("La date de début doit être antérieure ou égale à la date de fin."), true);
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
            QStringLiteral("%1 enregistré.").arg(QFileInfo(path).fileName()));
        setStatusMessage(QStringLiteral("PDF généré : %1").arg(path));
    } else {
        setStatusMessage(m_context.reports().lastError(), true);
        QMessageBox::warning(this, QStringLiteral("Erreur PDF"), m_context.reports().lastError());
    }
}

void DocumentExportDialog::onGenerateCsv()
{
    TransactionFilter filter;
    QString baseName = QStringLiteral("transactions.csv");
    if (m_csvScopeCombo != nullptr && m_csvScopeCombo->currentData().toInt() == 1) {
        const QDate from = m_fromEdit->date();
        const QDate to = m_toEdit->date();
        if (from > to) {
            setStatusMessage(QStringLiteral("La date de début doit être antérieure ou égale à la date de fin."), true);
            return;
        }
        filter.from = from;
        filter.to = to;
        filter.accountId = m_accountCombo->currentData().toInt();
        baseName = QStringLiteral("transactions_%1_%2.csv")
                       .arg(from.toString(QStringLiteral("yyyyMMdd")),
                            to.toString(QStringLiteral("yyyyMMdd")));
    }

    const QString path = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("Exporter les transactions en CSV"),
        m_context.settings().lastDirectory() + QLatin1Char('/') + baseName,
        QStringLiteral("CSV (*.csv)"));
    if (path.isEmpty()) {
        return;
    }

    m_context.settings().setLastDirectory(QFileInfo(path).absolutePath());
    if (m_context.importExport().exportCsv(path, filter)) {
        m_context.pushNotification(QStringLiteral("Export CSV terminé"), QFileInfo(path).fileName());
        setStatusMessage(QStringLiteral("CSV exporté : %1").arg(path));
    } else {
        setStatusMessage(m_context.importExport().lastError(), true);
        QMessageBox::warning(this, QStringLiteral("Erreur CSV"), m_context.importExport().lastError());
    }
}

void DocumentExportDialog::onGenerateJson()
{
    const QString path = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("Exporter la sauvegarde JSON"),
        m_context.settings().lastDirectory() + QStringLiteral("/cashflood_export.json"),
        QStringLiteral("JSON (*.json)"));
    if (path.isEmpty()) {
        return;
    }

    m_context.settings().setLastDirectory(QFileInfo(path).absolutePath());
    if (m_context.importExport().exportJson(path)) {
        m_context.pushNotification(QStringLiteral("Export JSON terminé"), QFileInfo(path).fileName());
        setStatusMessage(QStringLiteral("JSON exporté : %1").arg(path));
    } else {
        setStatusMessage(m_context.importExport().lastError(), true);
        QMessageBox::warning(this, QStringLiteral("Erreur JSON"), m_context.importExport().lastError());
    }
}

void DocumentExportDialog::onOpenImport()
{
    ImportExportDialog dlg(m_context, this);
    dlg.exec();
}
