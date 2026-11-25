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

// Constantes textuelles stockées dans budgets.period et recurring_transactions.frequency
const QString kPeriodDaily = QStringLiteral("daily");
const QString kPeriodWeekly = QStringLiteral("weekly");
const QString kPeriodMonthly = QStringLiteral("monthly");
const QString kPeriodYearly = QStringLiteral("yearly");

// Constantes textuelles stockées dans settings (clé theme)
const QString kThemeLight = QStringLiteral("light");
const QString kThemeDark = QStringLiteral("dark");

// Constantes textuelles stockées dans debts.kind
const QString kDebtPayable = QStringLiteral("payable");
const QString kDebtReceivable = QStringLiteral("receivable");

/**
 * @brief Renseigne le booléen de statut si l'appelant a fourni un pointeur non nul.
 * @param ok Pointeur de sortie optionnel.
 * @param success true si la conversion a reconnu la chaîne, false sinon.
 */
void setConversionStatus(bool *ok, bool success)
{
    if (ok != nullptr) {
        *ok = success;
    }
}

} // namespace

QString toString(AccountType type)
{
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
    return kAccountOther;
}

AccountType accountTypeFromString(const QString &text, bool *ok)
{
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

    setConversionStatus(ok, false);
    return AccountType::Other;
}

QString toString(CategoryKind kind)
{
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

CategoryKind categoryKindFromString(const QString &text, bool *ok)
{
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

    setConversionStatus(ok, false);
    return CategoryKind::Both;
}

QString toString(TransactionKind kind)
{
    switch (kind) {
    case TransactionKind::Income:
        return kKindIncome;
    case TransactionKind::Expense:
        return kKindExpense;
    }
    return kKindExpense;
}

TransactionKind transactionKindFromString(const QString &text, bool *ok)
{
    if (text == kKindIncome) {
        setConversionStatus(ok, true);
        return TransactionKind::Income;
    }
    if (text == kKindExpense) {
        setConversionStatus(ok, true);
        return TransactionKind::Expense;
    }

    setConversionStatus(ok, false);
    return TransactionKind::Expense;
}

QString toString(BudgetPeriod period)
{
    switch (period) {
    case BudgetPeriod::Weekly:
        return kPeriodWeekly;
    case BudgetPeriod::Monthly:
        return kPeriodMonthly;
    case BudgetPeriod::Yearly:
        return kPeriodYearly;
    }
    return kPeriodMonthly;
}

BudgetPeriod budgetPeriodFromString(const QString &text, bool *ok)
{
    if (text == kPeriodWeekly) {
        setConversionStatus(ok, true);
        return BudgetPeriod::Weekly;
    }
    if (text == kPeriodMonthly) {
        setConversionStatus(ok, true);
        return BudgetPeriod::Monthly;
    }
    if (text == kPeriodYearly) {
        setConversionStatus(ok, true);
        return BudgetPeriod::Yearly;
    }

    setConversionStatus(ok, false);
    return BudgetPeriod::Monthly;
}

QString toString(RecurrenceFrequency frequency)
{
    switch (frequency) {
    case RecurrenceFrequency::Daily:
        return kPeriodDaily;
    case RecurrenceFrequency::Weekly:
        return kPeriodWeekly;
    case RecurrenceFrequency::Monthly:
        return kPeriodMonthly;
    case RecurrenceFrequency::Yearly:
        return kPeriodYearly;
    }
    return kPeriodMonthly;
}

RecurrenceFrequency recurrenceFrequencyFromString(const QString &text, bool *ok)
{
    if (text == kPeriodDaily) {
        setConversionStatus(ok, true);
        return RecurrenceFrequency::Daily;
    }
    if (text == kPeriodWeekly) {
        setConversionStatus(ok, true);
        return RecurrenceFrequency::Weekly;
    }
    if (text == kPeriodMonthly) {
        setConversionStatus(ok, true);
        return RecurrenceFrequency::Monthly;
    }
    if (text == kPeriodYearly) {
        setConversionStatus(ok, true);
        return RecurrenceFrequency::Yearly;
    }

    setConversionStatus(ok, false);
    return RecurrenceFrequency::Monthly;
}

QString toString(ThemeMode mode)
{
    switch (mode) {
    case ThemeMode::Light:
        return kThemeLight;
    case ThemeMode::Dark:
        return kThemeDark;
    }
    return kThemeLight;
}

ThemeMode themeModeFromString(const QString &text, bool *ok)
{
    if (text == kThemeLight) {
        setConversionStatus(ok, true);
        return ThemeMode::Light;
    }
    if (text == kThemeDark) {
        setConversionStatus(ok, true);
        return ThemeMode::Dark;
    }

    setConversionStatus(ok, false);
    return ThemeMode::Light;
}

QString toString(DebtKind kind)
{
    return (kind == DebtKind::Receivable) ? kDebtReceivable : kDebtPayable;
}

DebtKind debtKindFromString(const QString &text, bool *ok)
{
    if (text == kDebtPayable) {
        setConversionStatus(ok, true);
        return DebtKind::Payable;
    }
    if (text == kDebtReceivable) {
        setConversionStatus(ok, true);
        return DebtKind::Receivable;
    }

    setConversionStatus(ok, false);
    return DebtKind::Payable;
}
