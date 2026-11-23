/**
 * @file Enums.h
 * @brief Énumérations du domaine métier et conversions vers/depuis les textes stockés dans SQLite.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_MODELS_ENUMS_H
#define CASHFLOOD_MODELS_ENUMS_H

#include <QString>

namespace CashfloodEnums {

/**
 * @brief Types de comptes financiers pris en charge par l'application (F2).
 */
enum class AccountType
{
    MobileMoney, ///< Compte Mobile Money ("mobile_money" en base)
    Savings,     ///< Compte d'épargne ("savings" en base)
    Wallet,      ///< Portefeuille espèces ("wallet" en base)
    Bank,        ///< Compte bancaire courant ("bank" en base)
    Other        ///< Autre type de compte ("other" en base, valeur de repli)
};

/**
 * @brief Nature des opérations autorisées pour une catégorie (F3).
 */
enum class CategoryKind
{
    Income,  ///< Catégorie réservée aux revenus ("income" en base)
    Expense, ///< Catégorie réservée aux dépenses ("expense" en base)
    Both     ///< Catégorie mixte revenus et dépenses ("both" en base, valeur de repli)
};

/**
 * @brief Sens d'une opération financière unitaire (F1).
 */
enum class TransactionKind
{
    Income, ///< Entrée d'argent qui augmente le solde ("income" en base)
    Expense ///< Sortie d'argent qui diminue le solde ("expense" en base, valeur de repli)
};

} // namespace CashfloodEnums

// Exposition dans l'espace de noms global tout en isolant l'ADL de QTest::toString dans QCOMPARE
using CashfloodEnums::AccountType;
using CashfloodEnums::CategoryKind;
using CashfloodEnums::TransactionKind;

/**
 * @brief Convertit un type de compte en identifiant textuel stable pour SQLite.
 * @param type Valeur de l'énumération AccountType.
 * @return Chaîne normalisée ("mobile_money", "savings", "wallet", "bank" ou "other").
 */
QString toString(AccountType type);

/**
 * @brief Convertit un texte issu de SQLite en valeur AccountType.
 * @param text Chaîne lue en base de données.
 * @param ok Pointeur optionnel mis à true si le texte est reconnu, false sinon.
 * @return Type de compte correspondant, ou AccountType::Other si le texte est inconnu.
 */
AccountType accountTypeFromString(const QString &text, bool *ok = nullptr);

/**
 * @brief Convertit un type de catégorie en identifiant textuel stable pour SQLite.
 * @param kind Valeur de l'énumération CategoryKind.
 * @return Chaîne normalisée ("income", "expense" ou "both").
 */
QString toString(CategoryKind kind);

/**
 * @brief Convertit un texte issu de SQLite en valeur CategoryKind.
 * @param text Chaîne lue en base de données.
 * @param ok Pointeur optionnel mis à true si le texte est reconnu, false sinon.
 * @return Type de catégorie correspondant, ou CategoryKind::Both si le texte est inconnu.
 */
CategoryKind categoryKindFromString(const QString &text, bool *ok = nullptr);

/**
 * @brief Convertit un type de transaction en identifiant textuel stable pour SQLite.
 * @param kind Valeur de l'énumération TransactionKind.
 * @return Chaîne normalisée ("income" ou "expense").
 */
QString toString(TransactionKind kind);

/**
 * @brief Convertit un texte issu de SQLite en valeur TransactionKind.
 * @param text Chaîne lue en base de données.
 * @param ok Pointeur optionnel mis à true si le texte est reconnu, false sinon.
 * @return Type de transaction correspondant, ou TransactionKind::Expense si le texte est inconnu.
 */
TransactionKind transactionKindFromString(const QString &text, bool *ok = nullptr);

#endif // CASHFLOOD_MODELS_ENUMS_H
