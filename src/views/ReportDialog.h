/**
 * @file ReportDialog.h
 * @brief Dialogue d'export de rapport PDF par plage de dates et par compte (B6).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_REPORTDIALOG_H
#define CASHFLOOD_VIEWS_REPORTDIALOG_H

#include "services/AppContext.h"
#include "views/RichDateEdit.h"

#include <QComboBox>
#include <QDialog>

/**
 * @brief Fenêtre de paramétrage du rapport PDF (date début, date fin et compte).
 */
class ReportDialog : public QDialog
{
    Q_OBJECT

public:
    /**
     * @brief Construit la modale de génération de rapport PDF.
     * @param context Contexte applicatif donnant accès aux comptes et au service PDF.
     * @param parent Fenêtre parente éventuelle.
     */
    explicit ReportDialog(AppContext &context, QWidget *parent = nullptr);

private slots:
    void onExportPdf();

private:
    AppContext &m_context;
    RichDateEdit *m_fromEdit = nullptr;
    RichDateEdit *m_toEdit = nullptr;
    QComboBox *m_accountCombo = nullptr;
};

#endif // CASHFLOOD_VIEWS_REPORTDIALOG_H
