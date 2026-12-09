/**
 * @file MonthlySummary.h
 * @brief Synthèse financière mensuelle pour le tableau de bord et le rapport PDF (B2, B6).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_MODELS_MONTHLYSUMMARY_H
#define CASHFLOOD_MODELS_MONTHLYSUMMARY_H

#include "models/CategoryTotal.h"

#include <QDate>
#include <QList>
#include <QtGlobal>

/**
 * @brief Bilan journalier entrées vs sorties utilisé par la heatmap d'activité.
 */
struct DailyCashFlow
{
    qint64 income = 0;   ///< Gains cumulés sur la journée
    qint64 expenses = 0; ///< Dépenses cumulées sur la journée

    qint64 net() const { return income - expenses; }
};

/**
 * @brief Agrège les revenus, dépenses, solde net et principales catégories de dépenses d'un mois.
 */
struct MonthlySummary
{
    QDate month;                       ///< Premier jour du mois synthétisé
    qint64 income = 0;                 ///< Total des revenus du mois
    qint64 expenses = 0;               ///< Total des dépenses du mois
    qint64 net = 0;                    ///< Différence revenus - dépenses
    QList<CategoryTotal> topExpenses;  ///< Catégories de dépenses triées par montant décroissant
};

#endif // CASHFLOOD_MODELS_MONTHLYSUMMARY_H
