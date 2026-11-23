/**
 * @file RecurringTransaction.h
 * @brief Structure de données représentant une règle de transaction récurrente (B5).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_MODELS_RECURRINGTRANSACTION_H
#define CASHFLOOD_MODELS_RECURRINGTRANSACTION_H

#include "models/Enums.h"

#include <QDate>
#include <QString>
#include <QtGlobal>

/**
 * @brief Décrit un modèle de revenu ou de dépense généré automatiquement à échéance
 *        (loyer, salaire, abonnement) par RecurrenceService.
 */
struct RecurringTransaction
{
    int id = 0;                                                 ///< Identifiant SQLite (0 avant insertion)
    int accountId = 0;                                          ///< Compte cible des transactions générées
    int categoryId = 0;                                         ///< Catégorie cible des transactions générées
    TransactionKind kind = TransactionKind::Expense;            ///< Sens de l'opération générée
    qint64 amount = 0;                                          ///< Montant entier positif ou nul
    QString description;                                        ///< Libellé recopié sur chaque occurrence
    RecurrenceFrequency frequency = RecurrenceFrequency::Monthly; ///< Fréquence d'échéance
    QDate nextDue;                                              ///< Date de la prochaine occurrence à générer
    QDate endDate;                                              ///< Date de fin incluse (invalide = sans fin)
    bool active = true;                                         ///< true si la génération automatique est active
};

#endif // CASHFLOOD_MODELS_RECURRINGTRANSACTION_H
