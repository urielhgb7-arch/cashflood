/**
 * @file CommandPaletteDialog.h
 * @brief Palette de recherche visuelle (Ctrl+K) avec filtres, cartes icônes et bouton Sortir.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_COMMANDPALETTEDIALOG_H
#define CASHFLOOD_VIEWS_COMMANDPALETTEDIALOG_H

#include <QButtonGroup>
#include <QDialog>
#include <QString>

class AppContext;
class QLineEdit;
class QListWidget;
class QListWidgetItem;

/**
 * @brief Recherche visuelle par cartes (Écrans, Marchés BRVM/Crypto, Commandes et Saisie express).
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
    void resetDataRequested();
    void openDangerZoneRequested();

private slots:
    void rebuildResults();
    void executeItem(QListWidgetItem *item);

private:
    bool tryQuickAddTransaction(const QString &raw, QString *summaryOut) const;

    AppContext &m_context;
    QButtonGroup *m_scopeGroup = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QListWidget *m_resultsList = nullptr;
};

#endif // CASHFLOOD_VIEWS_COMMANDPALETTEDIALOG_H
