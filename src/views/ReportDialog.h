/**
 * @file ReportDialog.h
 * @brief Dialogue d'export de rapport mensuel au format PDF (B6).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_REPORTDIALOG_H
#define CASHFLOOD_VIEWS_REPORTDIALOG_H

#include <QDialog>

class AppContext;
class RichDateEdit;

class ReportDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ReportDialog(AppContext &context, QWidget *parent = nullptr);

private slots:
    void onExportPdf();

private:
    AppContext &m_context;
    RichDateEdit *m_monthEdit = nullptr;
};

#endif // CASHFLOOD_VIEWS_REPORTDIALOG_H
