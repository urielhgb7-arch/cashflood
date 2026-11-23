/**
 * @file Enums.cpp
 * @brief Implémentation des conversions explicites entre les énumérations métier et SQLite.
 * @author Groupe 08
 */

#include "models/Enums.h"

namespace {

// Constantes textuelles stockées dans la colonne accounts.type
const QString kAccountMobileMoney = QStringLiteral("mobile_money");
const QString kAccountSavings = QStringLiteral("savings");
const QString kAccountWallet = QStringLiteral("wallet");
const QString kAccountBank = QStringLiteral("bank");
const QString kAccountOther = QStringLiteral("other");

// Constantes textuelles stockées dans categories.kind et transactions.kind
const QString kKindIncome = QStringLiteral("income");
const QString kKindExpense = QStringLiteral("expense");
const QString kKindBoth = QStringLiteral("both");

/**
 * @brief Renseigne le booléen de statut si l'appelant a fourni un pointeur non nul.
 * @param ok Pointeur de sortie optionnel.
 * @param success true si la conversion a reconnu la chaîne, false sinon.
 */
void setConversionStatus(bool *ok, bool success)
{
    // On vérifie la présence du pointeur pour permettre un appel simple sans paramètre ok
    if (ok != nullptr) {
        *ok = success;
    }
}

} // namespace

/**
 * @brief Traduit un AccountType vers sa représentation SQLite en minuscules.
 * @param type Type de compte à convertir.
 * @return Identifiant textuel pour la base de données.
 */
QString toString(AccountType type)
{
    // Correspondance directe et explicite avec les valeurs persistées dans la table accounts
    switch (type) {
    case AccountType::MobileMoney:
        return kAccountMobileMoney;
    case AccountType::Savings:
        return kAccountSavings;
    case AccountType::Wallet:
        return kAccountWallet;
    case AccountType::Bank:
        return kAccountBank;
    case AccountType::Other:
        return kAccountOther;
    }

    // Repli défensif si une valeur entière hors énumération est passée
    return kAccountOther;
}

/**
 * @brief Analyse une chaîne SQLite pour reconstruire un AccountType.
 * @param text Texte lu en base.
 * @param ok Reçoit false si la chaîne ne correspond à aucun type de compte connu.
 * @return Valeur AccountType reconnue, ou AccountType::Other par défaut.
 */
AccountType accountTypeFromString(const QString &text, bool *ok)
{
    // Chaque cas valide confirme immédiatement la réussite et retourne l'énumération associée
    if (text == kAccountMobileMoney) {
        setConversionStatus(ok, true);
        return AccountType::MobileMoney;
    }
    if (text == kAccountSavings) {
        setConversionStatus(ok, true);
        return AccountType::Savings;
    }
    if (text == kAccountWallet) {
        setConversionStatus(ok, true);
        return AccountType::Wallet;
    }
    if (text == kAccountBank) {
        setConversionStatus(ok, true);
        return AccountType::Bank;
    }
    if (text == kAccountOther) {
        setConversionStatus(ok, true);
        return AccountType::Other;
    }

    // Une valeur corrompue ou inconnue est signalée via ok sans faire planter l'application
    setConversionStatus(ok, false);
    return AccountType::Other;
}

/**
 * @brief Traduit un CategoryKind vers sa représentation SQLite soumise au CHECK SQL.
 * @param kind Type de catégorie à convertir.
 * @return "income", "expense" ou "both".
 */
QString toString(CategoryKind kind)
{
    // Correspondance avec la contrainte CHECK (kind IN ('income', 'expense', 'both'))
    switch (kind) {
    case CategoryKind::Income:
        return kKindIncome;
    case CategoryKind::Expense:
        return kKindExpense;
    case CategoryKind::Both:
        return kKindBoth;
    }

    return kKindBoth;
}

/**
 * @brief Analyse une chaîne SQLite pour reconstruire un CategoryKind.
 * @param text Texte lu dans la colonne categories.kind.
 * @param ok Reçoit false si le texte n'est pas reconnu.
 * @return Valeur CategoryKind reconnue, ou CategoryKind::Both par défaut.
 */
CategoryKind categoryKindFromString(const QString &text, bool *ok)
{
    // Vérification explicite des trois seules valeurs autorisées par le schéma SQL
    if (text == kKindIncome) {
        setConversionStatus(ok, true);
        return CategoryKind::Income;
    }
    if (text == kKindExpense) {
        setConversionStatus(ok, true);
        return CategoryKind::Expense;
    }
    if (text == kKindBoth) {
        setConversionStatus(ok, true);
        return CategoryKind::Both;
    }

    // Repli sur Both (compatible revenus et dépenses) si la chaîne est invalide
    setConversionStatus(ok, false);
    return CategoryKind::Both;
}

/**
 * @brief Traduit un TransactionKind vers sa représentation SQLite soumise au CHECK SQL.
 * @param kind Sens de l'opération à convertir.
 * @return "income" ou "expense".
 */
QString toString(TransactionKind kind)
{
    // Correspondance avec la contrainte CHECK (kind IN ('income', 'expense'))
    switch (kind) {
    case TransactionKind::Income:
        return kKindIncome;
    case TransactionKind::Expense:
        return kKindExpense;
    }

    return kKindExpense;
}

/**
 * @brief Analyse une chaîne SQLite pour reconstruire un TransactionKind.
 * @param text Texte lu dans la colonne transactions.kind.
 * @param ok Reçoit false si le texte n'est ni "income" ni "expense".
 * @return Valeur TransactionKind reconnue, ou TransactionKind::Expense par défaut.
 */
TransactionKind transactionKindFromString(const QString &text, bool *ok)
{
    // Une transaction est strictement soit un revenu soit une dépense ("both" y est interdit)
    if (text == kKindIncome) {
        setConversionStatus(ok, true);
        return TransactionKind::Income;
    }
    if (text == kKindExpense) {
        setConversionStatus(ok, true);
        return TransactionKind::Expense;
    }

    // Repli conservateur sur Expense tout en signalant l'anomalie à l'appelant
    setConversionStatus(ok, false);
    return TransactionKind::Expense;
}
