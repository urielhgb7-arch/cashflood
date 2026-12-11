/**
 * @file TransactionFilter.h
 * @brief Critères de recherche et de filtrage multicritère des transactions (F5, B4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_MODELS_TRANSACTIONFILTER_H
#define CASHFLOOD_MODELS_TRANSACTIONFILTER_H

#include <QDate>
#include <QString>
#include <QtGlobal>

/**
 * @brief Regroupe les filtres optionnels appliqués lors d'une recherche de transactions.
 *        Les valeurs sentinelles (0 pour les identifiants, -1 pour le type et les montants,
 *        chaîne vide ou QDate invalide) indiquent qu'aucune contrainte n'est posée sur ce champ.
 */
struct TransactionFilter
{
    QString text;          ///< Sous-chaîne recherchée dans la description (vide = pas de filtre)
    QDate from;            ///< Date de début incluse (invalide = pas de borne minimale)
    QDate to;              ///< Date de fin incluse (invalide = pas de borne maximale)
    int accountId = 0;     ///< Identifiant du compte (0 = tous les comptes)
    int categoryId = 0;    ///< Identifiant de la catégorie (0 = toutes les catégories)
    int kind = -1;         ///< Type d'opération : -1 = tous, sinon static_cast<int>(TransactionKind)
    int transferFilter = -1; ///< Filtre virements : -1 = tout, 0 = hors virements, 1 = virements seuls
    qint64 minAmount = -1; ///< Montant minimum inclus (-1 = pas de borne minimale)
    qint64 maxAmount = -1; ///< Montant maximum inclus (-1 = pas de borne maximale)
    int tagId = 0;         ///< Identifiant d'étiquette obligatoire (0 = toutes les étiquettes)
};

#endif // CASHFLOOD_MODELS_TRANSACTIONFILTER_H
