/**
 * @file Debt.h
 * @brief Modèle métier d'une dette (à payer) ou créance (à recevoir).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_MODELS_DEBT_H
#define CASHFLOOD_MODELS_DEBT_H

#include "models/Enums.h"

#include <QDate>
#include <QString>
#include <QtGlobal>

/**
 * @brief Représente un engagement financier suivi par échéance et paiements successifs.
 */
struct Debt
{
    int id = 0;                          ///< Identifiant SQLite (0 tant que non enregistré)
    QString title;                       ///< Libellé de la dette ou créance
    QString counterparty;                ///< Nom du créancier ou débiteur
    DebtKind kind = DebtKind::Payable;   ///< Dette à payer ou créance à encaisser
    qint64 totalAmount = 0;              ///< Montant initial en plus petite unité monétaire
    qint64 paidAmount = 0;               ///< Cumul déjà réglé
    QDate createdDate;                   ///< Date de création / contrat
    QDate dueDate;                       ///< Date d'échéance prévue (optionnelle)
    QString notes;                       ///< Précisions complémentaires

    qint64 remainingAmount() const
    {
        return qMax<qint64>(0, totalAmount - paidAmount);
    }

    bool isSettled() const
    {
        return totalAmount > 0 && paidAmount >= totalAmount;
    }

    double progressRatio() const
    {
        if (totalAmount <= 0) {
            return 0.0;
        }
        return qBound(0.0, static_cast<double>(paidAmount) / static_cast<double>(totalAmount), 1.0);
    }

    bool isOverdue(const QDate &today = QDate::currentDate()) const
    {
        return !isSettled() && dueDate.isValid() && dueDate < today;
    }
};

/**
 * @brief Synthèse globale des dettes et créances pour les indicateurs et graphiques.
 */
struct DebtSummary
{
    qint64 totalPayableRemaining = 0;
    qint64 totalReceivableRemaining = 0;
    qint64 totalSettledAmount = 0;
    int activePayableCount = 0;
    int activeReceivableCount = 0;
    int overdueCount = 0;
};

#endif // CASHFLOOD_MODELS_DEBT_H
