/**
 * @file BudgetStatus.h
 * @brief État calculé d'un budget sur sa période courante (F4, B2, B6).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_MODELS_BUDGETSTATUS_H
#define CASHFLOOD_MODELS_BUDGETSTATUS_H

#include "models/Budget.h"

#include <QDate>
#include <QtGlobal>

/**
 * @brief Regroupe un budget, sa fenêtre temporelle active et sa consommation mesurée.
 */
struct BudgetStatus
{
    Budget budget;              ///< Définition du budget évalué
    QDate periodStart;          ///< Date de début incluse de la période courante
    QDate periodEnd;            ///< Date de fin incluse de la période courante
    qint64 spent = 0;           ///< Total entier dépensé sur la période
    double percentUsed = 0.0;   ///< Ratio consommé (spent / limitAmount, 0.0 si plafond nul)
    bool overLimit = false;     ///< true si les dépenses dépassent strictement le plafond
};

#endif // CASHFLOOD_MODELS_BUDGETSTATUS_H
