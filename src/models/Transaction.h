/**
 * @file Transaction.h
 * @brief Structure de données représentant une opération financière unitaire (F1).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_MODELS_TRANSACTION_H
#define CASHFLOOD_MODELS_TRANSACTION_H

#include "models/Enums.h"

#include <QDate>
#include <QString>
#include <QtGlobal>

/**
 * @brief Représente un mouvement d'argent (revenu ou dépense) rattaché à un compte et une catégorie.
 */
struct Transaction
{
    int id = 0;                                      ///< Identifiant SQLite (0 avant insertion)
    int accountId = 0;                               ///< Identifiant du compte concerné
    int categoryId = 0;                              ///< Identifiant de la catégorie associée
    TransactionKind kind = TransactionKind::Expense; ///< Sens du mouvement (Income ou Expense)
    qint64 amount = 0;                               ///< Montant entier positif ou nul (en plus petite unité)
    QDate date;                                      ///< Date de l'opération (formatée en ISO AAAA-MM-JJ en base)
    QString description;                             ///< Libellé ou note décrivant l'opération
};

#endif // CASHFLOOD_MODELS_TRANSACTION_H
