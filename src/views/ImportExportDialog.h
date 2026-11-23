/**
 * @file ImportExportDialog.h
 * @brief Dialogue d'import/export CSV et JSON avec rapport détaillé d'erreurs (B3).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_IMPORTEXPORTDIALOG_H
#define CASHFLOOD_VIEWS_IMPORTEXPORTDIALOG_H

#include <QDialog>

class AppContext;
class QComboBox;
class QTextEdit;

class ImportExportDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ImportExportDialog(AppContext &context, QWidget *parent = nullptr);

private slots:
    void onExportCsv();
    void onExportJson();
    void onImportCsv();
    void onImportJson();

private:
    AppContext &m_context;
    QComboBox *m_accountCombo = nullptr;
    QTextEdit *m_logEdit = nullptr;
};

#endif // CASHFLOOD_VIEWS_IMPORTEXPORTDIALOG_H
