/**
 * @file Account.h
 * @brief Structure de données représentant un compte financier ou portefeuille (F2).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_MODELS_ACCOUNT_H
#define CASHFLOOD_MODELS_ACCOUNT_H

#include "models/Enums.h"

#include <QString>
#include <QtGlobal>

/**
 * @brief Contient les attributs persistés d'un compte utilisateur.
 *        Le solde courant n'est pas stocké ici : il est calculé à la volée par AccountService.
 */
struct Account
{
    int id = 0;                               ///< Identifiant SQLite (0 tant que le compte n'est pas inséré)
    QString name;                             ///< Nom affiché du compte
    AccountType type = AccountType::Other;    ///< Catégorie de compte (MobileMoney, Savings, Wallet, Bank, Other)
    qint64 initialBalance = 0;                ///< Solde initial en plus petite unité monétaire (entier)
    QString currency = QStringLiteral("XOF"); ///< Code devise par défaut (Franc CFA)
    QString color;                            ///< Code couleur hexadécimal (#RRGGBB)
    int position = 0;                         ///< Position d'affichage pour le tri et le glisser-déposer
};

#endif // CASHFLOOD_MODELS_ACCOUNT_H
