/**
 * @file RecurringTransfer.h
 * @brief Structure de données représentant un virement automatique planifié entre deux comptes.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_MODELS_RECURRINGTRANSFER_H
#define CASHFLOOD_MODELS_RECURRINGTRANSFER_H

#include "models/Enums.h"

#include <QDate>
#include <QString>
#include <QtGlobal>

/**
 * @brief Modèle d'un transfert périodique automatique entre un compte source et un compte cible.
 */
struct RecurringTransfer
{
    int id = 0;                                             ///< Identifiant SQLite
    int fromAccountId = 0;                                  ///< Compte source à débiter
    int toAccountId = 0;                                    ///< Compte destination à créditer
    qint64 amount = 0;                                      ///< Montant positif du virement
    QString description;                                    ///< Motif du virement automatique
    RecurrenceFrequency frequency = RecurrenceFrequency::Monthly; ///< Périodicité
    QDate nextDue;                                          ///< Prochaine échéance planifiée
    QDate endDate;                                          ///< Date de fin optionnelle
    bool active = true;                                     ///< Règle active ou mise en pause
};

#endif // CASHFLOOD_MODELS_RECURRINGTRANSFER_H
