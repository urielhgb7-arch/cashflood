/**
 * @file Transaction.h
 * @brief Structure de données représentant une opération financière unitaire (F1, B4, B5).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_MODELS_TRANSACTION_H
#define CASHFLOOD_MODELS_TRANSACTION_H

#include "models/Enums.h"

#include <QDate>
#include <QList>
#include <QString>
#include <QtGlobal>

/**
 * @brief Représente un mouvement d'argent (revenu ou dépense) rattaché à un compte,
 *        une catégorie, une récurrence optionnelle et des étiquettes.
 */
struct Transaction
{
    int id = 0;                                      ///< Identifiant SQLite (0 avant insertion)
    int accountId = 0;                               ///< Identifiant du compte concerné
    int categoryId = 0;                              ///< Identifiant de la catégorie associée
    TransactionKind kind = TransactionKind::Expense; ///< Sens du mouvement (Income ou Expense)
    qint64 amount = 0;                               ///< Montant entier positif ou nul
    QDate date;                                      ///< Date de l'opération (ISO AAAA-MM-JJ en base)
    QString description;                             ///< Libellé ou note décrivant l'opération
    int recurringId = 0;                             ///< Identifiant de la règle récurrente source (0 si manuelle)
    bool isTransfer = false;                         ///< Vrai s'il s'agit d'un virement interne entre comptes
    QList<int> tagIds;                               ///< Identifiants des étiquettes associées (table transaction_tags)
};

#endif // CASHFLOOD_MODELS_TRANSACTION_H
