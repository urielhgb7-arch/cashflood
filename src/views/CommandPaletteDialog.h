/**
 * @file CommandPaletteDialog.h
 * @brief Palette de commandes rapides (Ctrl+K) : navigation, tickers et saisie express.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_COMMANDPALETTEDIALOG_H
#define CASHFLOOD_VIEWS_COMMANDPALETTEDIALOG_H

#include <QDialog>
#include <QString>

class AppContext;
class QLineEdit;
class QListWidget;
class QListWidgetItem;

/**
 * @brief Permet de naviguer au clavier, sauter vers un actif (SNTS, BTC) ou saisir "+4500 transport".
 */
class CommandPaletteDialog : public QDialog
{
    Q_OBJECT

public:
    explicit CommandPaletteDialog(AppContext &context, QWidget *parent = nullptr);

signals:
    void navigateRequested(int pageIndex);
    void openSimulatorRequested();
    void togglePrivacyRequested();
    void toggleThemeRequested();
    void focusSymbolRequested(const QString &symbol);

private slots:
    void rebuildResults(const QString &query);
    void executeItem(QListWidgetItem *item);

private:
    bool tryQuickAddTransaction(const QString &raw, QString *summaryOut) const;

    AppContext &m_context;
    QLineEdit *m_searchEdit = nullptr;
    QListWidget *m_resultsList = nullptr;
};

#endif // CASHFLOOD_VIEWS_COMMANDPALETTEDIALOG_H
