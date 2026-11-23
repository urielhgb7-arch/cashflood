/**
 * @file BudgetService.h
 * @brief Logique métier des budgets : calcul des périodes, suivi de consommation et alertes (F4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_BUDGETSERVICE_H
#define CASHFLOOD_SERVICES_BUDGETSERVICE_H

#include "models/Budget.h"
#include "models/BudgetStatus.h"

#include <QDate>
#include <QList>
#include <QObject>
#include <QString>

class BudgetRepository;
class TransactionRepository;

/**
 * @brief Gère les budgets par catégorie(s), calcule leur fenêtre active et émet budgetExceeded().
 */
class BudgetService : public QObject
{
    Q_OBJECT

public:
    BudgetService(BudgetRepository &budgetRepo,
                  TransactionRepository &transactionRepo,
                  QObject *parent = nullptr);

    bool create(Budget &budget);
    bool update(const Budget &budget);
    bool remove(int id);
    QList<Budget> findAll() const;

    /**
     * @brief Évalue un budget sur la période contenant refDate sans jamais diviser par zéro.
     */
    BudgetStatus status(int budgetId, const QDate &refDate = QDate::currentDate()) const;

    /**
     * @brief Évalue l'ensemble des budgets enregistrés à la date refDate.
     */
    QList<BudgetStatus> allStatuses(const QDate &refDate = QDate::currentDate()) const;

    /**
     * @brief Réévalue les budgets actifs couvrant categoryId à txDate et émet budgetExceeded()
     *        si le plafond est dépassé.
     */
    void checkBudgetsForCategory(int categoryId, const QDate &txDate);

    QString lastError() const;

signals:
    void budgetsChanged();
    void budgetExceeded(int budgetId);

private:
    BudgetStatus computeStatus(const Budget &budget, const QDate &refDate) const;

    BudgetRepository &m_budgetRepo;
    TransactionRepository &m_transactionRepo;
    mutable QString m_lastError;
};

#endif // CASHFLOOD_SERVICES_BUDGETSERVICE_H
