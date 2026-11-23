/**
 * @file Budget.h
 * @brief Structure de données représentant un budget et ses catégories rattachées (F4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_MODELS_BUDGET_H
#define CASHFLOOD_MODELS_BUDGET_H

#include "models/Enums.h"

#include <QDate>
#include <QList>
#include <QString>
#include <QtGlobal>

/**
 * @brief Définit un plafond de dépenses sur une période pour une ou plusieurs catégories.
 */
struct Budget
{
    int id = 0;                                   ///< Identifiant SQLite (0 avant insertion)
    QString name;                                 ///< Intitulé du budget
    qint64 limitAmount = 0;                       ///< Plafond de dépenses autorisé (entier strictement positif)
    BudgetPeriod period = BudgetPeriod::Monthly;  ///< Périodicité du budget (Weekly, Monthly ou Yearly)
    QDate startDate;                              ///< Date de début de référence de la période suivie
    bool active = true;                           ///< Indique si le suivi de ce budget est actif
    QList<int> categoryIds;                       ///< Identifiants des catégories liées via budget_categories
};

#endif // CASHFLOOD_MODELS_BUDGET_H
