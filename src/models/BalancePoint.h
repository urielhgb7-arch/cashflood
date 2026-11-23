/**
 * @file BalancePoint.h
 * @brief Point chronologique d'évolution du solde pour les courbes financières (B2).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_MODELS_BALANCEPOINT_H
#define CASHFLOOD_MODELS_BALANCEPOINT_H

#include <QDate>
#include <QtGlobal>

/**
 * @brief Associe une date (fin de mois) au solde cumulé constaté à cette date.
 */
struct BalancePoint
{
    QDate date;         ///< Date de mesure du solde
    qint64 balance = 0; ///< Solde entier cumulé à cette date
};

#endif // CASHFLOOD_MODELS_BALANCEPOINT_H
