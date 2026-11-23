/**
 * @file AccountView.h
 * @brief Vue moderne de gestion complète des comptes en cartes bancaires avec réorganisation (F2).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_ACCOUNTVIEW_H
#define CASHFLOOD_VIEWS_ACCOUNTVIEW_H

#include "models/Enums.h"

#include <QWidget>

class AccountListModel;
class AppContext;
class QFrame;
class QLabel;
class QListView;
class QPushButton;

/**
 * @brief Affiche les comptes sous forme de cartes riches (solde, type, devise, couleur),
 *        avec création, modification, suppression sécurisée, glisser-déposer et boutons Monter/Descendre.
 */
class AccountView : public QWidget
{
    Q_OBJECT

public:
    explicit AccountView(AppContext &context, QWidget *parent = nullptr);

private slots:
    void onAdd();
    void onEdit();
    void onDelete();
    void onMoveUp();
    void onMoveDown();
    void updateSummaryAndButtons();

private:
    AppContext &m_context;
    AccountListModel *m_model = nullptr;
    QListView *m_listView = nullptr;
    QFrame *m_emptyState = nullptr;
    QLabel *m_totalLabel = nullptr;
    QLabel *m_countLabel = nullptr;
    QPushButton *m_editBtn = nullptr;
    QPushButton *m_deleteBtn = nullptr;
    QPushButton *m_upBtn = nullptr;
    QPushButton *m_downBtn = nullptr;
};

#endif // CASHFLOOD_VIEWS_ACCOUNTVIEW_H
