/**
 * @file DocumentExportDialog.h
 * @brief Fenêtre compacte de sélection et génération de documents (PDF, CSV, JSON) par période et par compte.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_DOCUMENTEXPORTDIALOG_H
#define CASHFLOOD_VIEWS_DOCUMENTEXPORTDIALOG_H

#include "services/AppContext.h"
#include "views/RichDateEdit.h"
#include "views/UiIcons.h"

#include <QComboBox>
#include <QDialog>
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QString>

/**
 * @brief Propose de générer un rapport PDF (plage début/fin et compte), un relevé CSV ou une archive JSON.
 */
class DocumentExportDialog : public QDialog
{
    Q_OBJECT

public:
    /**
     * @brief Construit la fenêtre de choix des documents à générer.
     * @param context Contexte applicatif centralisant rapports, comptes et import/export.
     * @param parent Fenêtre parente éventuelle.
     */
    explicit DocumentExportDialog(AppContext &context, QWidget *parent = nullptr);

private slots:
    void onGeneratePdf();
    void onGenerateCsv();
    void onGenerateJson();
    void onOpenImport();

private:
    QFrame *buildFormatCard(const QString &badge,
                            const QString &accentHex,
                            UiIcons::Kind iconKind,
                            const QString &title,
                            const QString &description,
                            QWidget *controlsWidget,
                            const QString &actionText,
                            bool primaryAction,
                            QPushButton **actionButtonOut);
    void setStatusMessage(const QString &text, bool isError = false);

    AppContext &m_context;
    RichDateEdit *m_fromEdit = nullptr;
    RichDateEdit *m_toEdit = nullptr;
    QComboBox *m_accountCombo = nullptr;
    QComboBox *m_csvScopeCombo = nullptr;
    QLabel *m_statusLabel = nullptr;
};

#endif // CASHFLOOD_VIEWS_DOCUMENTEXPORTDIALOG_H
