/**
 * @file ReportDialog.cpp
 * @brief Implémentation du dialogue de génération de rapport PDF (B6).
 * @author Groupe 08
 */

#include "views/ReportDialog.h"

#include "services/AppContext.h"
#include "services/ReportService.h"
#include "services/SettingsService.h"

#include <QDateEdit>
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
    setWindowTitle(QStringLiteral("Exporter un rapport mensuel PDF"));
    setMinimumWidth(360);

    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout();

    m_monthEdit = new QDateEdit(QDate::currentDate(), this);
    m_monthEdit->setDisplayFormat(QStringLiteral("MM/yyyy"));
    m_monthEdit->setCalendarPopup(true);

    form->addRow(QStringLiteral("Mois du rapport :"), m_monthEdit);

    auto *exportBtn = new QPushButton(QStringLiteral("Générer le PDF..."), this);
    exportBtn->setProperty("primary", true);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);

    layout->addLayout(form);
    layout->addWidget(exportBtn);
    layout->addWidget(buttons);

    connect(exportBtn, &QPushButton::clicked, this, &ReportDialog::onExportPdf);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::accept);
}

void ReportDialog::onExportPdf()
{
    const QDate month = m_monthEdit->date();
    const QString suggested = QStringLiteral("%1/rapport_%2.pdf")
                                  .arg(m_context.settings().lastDirectory(),
                                       month.toString(QStringLiteral("yyyy_MM")));
    const QString path = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("Enregistrer le rapport PDF"),
        suggested,
        QStringLiteral("PDF (*.pdf)"));
    if (path.isEmpty()) {
        return;
    }

    m_context.settings().setLastDirectory(QFileInfo(path).absolutePath());
    if (m_context.reports().exportMonthlyPdf(month, path)) {
        m_context.pushNotification(
            QStringLiteral("Rapport PDF généré"),
            QStringLiteral("Le fichier %1 est prêt dans %2.")
                .arg(QFileInfo(path).fileName(), QFileInfo(path).absolutePath()));
        QMessageBox::information(this,
                                 QStringLiteral("Rapport généré"),
                                 QStringLiteral("Le rapport mensuel PDF a été enregistré :\n%1").arg(path));
        accept();
    } else {
        QMessageBox::warning(this, QStringLiteral("Erreur PDF"), m_context.reports().lastError());
    }
}
