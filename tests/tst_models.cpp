/**
 * @file tst_models.cpp
 * @brief Tests unitaires des énumérations et des structures de données de src/models/.
 * @author Groupe 08
 */

#include "models/Account.h"
#include "models/BalancePoint.h"
#include "models/Budget.h"
#include "models/BudgetStatus.h"
#include "models/Category.h"
#include "models/CategoryTotal.h"
#include "models/Enums.h"
#include "models/ImportResult.h"
#include "models/MonthlySummary.h"
#include "models/RecurringTransaction.h"
#include "models/StockQuote.h"
#include "models/Tag.h"
#include "models/Transaction.h"
#include "models/TransactionFilter.h"

#include <QtTest>

/**
 * @brief Vérifie les conversions aller-retour des 6 énumérations, les valeurs de repli
 *        sur texte inconnu et les valeurs initiales de toutes les structures du modèle.
 */
class ModelsTest : public QObject
{
    Q_OBJECT

private slots:
    void testAccountTypeRoundTripAndUnknown()
    {
        QCOMPARE(toString(AccountType::MobileMoney), QStringLiteral("mobile_money"));
        QCOMPARE(toString(AccountType::Savings), QStringLiteral("savings"));
        QCOMPARE(toString(AccountType::Wallet), QStringLiteral("wallet"));
        QCOMPARE(toString(AccountType::Bank), QStringLiteral("bank"));
        QCOMPARE(toString(AccountType::Other), QStringLiteral("other"));

        const AccountType allTypes[] = {
            AccountType::MobileMoney,
            AccountType::Savings,
            AccountType::Wallet,
            AccountType::Bank,
            AccountType::Other};

        for (AccountType type : allTypes) {
            bool ok = false;
            const AccountType parsed = accountTypeFromString(toString(type), &ok);
            QVERIFY(ok);
            QCOMPARE(parsed, type);
        }

        bool okUnknown = true;
        QCOMPARE(accountTypeFromString(QStringLiteral("crypto_unknown"), &okUnknown),
                 AccountType::Other);
        QVERIFY(!okUnknown);
    }

    void testCategoryKindRoundTripAndUnknown()
    {
        QCOMPARE(toString(CategoryKind::Income), QStringLiteral("income"));
        QCOMPARE(toString(CategoryKind::Expense), QStringLiteral("expense"));
        QCOMPARE(toString(CategoryKind::Both), QStringLiteral("both"));

        const CategoryKind allKinds[] = {
            CategoryKind::Income,
            CategoryKind::Expense,
            CategoryKind::Both};

        for (CategoryKind kind : allKinds) {
            bool ok = false;
            const CategoryKind parsed = categoryKindFromString(toString(kind), &ok);
            QVERIFY(ok);
            QCOMPARE(parsed, kind);
        }

        bool okUnknown = true;
        QCOMPARE(categoryKindFromString(QStringLiteral("invalid_kind"), &okUnknown),
                 CategoryKind::Both);
        QVERIFY(!okUnknown);
    }

    void testTransactionKindRoundTripAndUnknown()
    {
        QCOMPARE(toString(TransactionKind::Income), QStringLiteral("income"));
        QCOMPARE(toString(TransactionKind::Expense), QStringLiteral("expense"));

        const TransactionKind allKinds[] = {
            TransactionKind::Income,
            TransactionKind::Expense};

        for (TransactionKind kind : allKinds) {
            bool ok = false;
            const TransactionKind parsed = transactionKindFromString(toString(kind), &ok);
            QVERIFY(ok);
            QCOMPARE(parsed, kind);
        }

        bool okUnknown = true;
        QCOMPARE(transactionKindFromString(QStringLiteral("both"), &okUnknown),
                 TransactionKind::Expense);
        QVERIFY(!okUnknown);
    }

    void testBudgetPeriodRecurrenceAndThemeEnums()
    {
        // BudgetPeriod
        QCOMPARE(toString(BudgetPeriod::Weekly), QStringLiteral("weekly"));
        QCOMPARE(toString(BudgetPeriod::Monthly), QStringLiteral("monthly"));
        QCOMPARE(toString(BudgetPeriod::Yearly), QStringLiteral("yearly"));
        bool ok = false;
        QCOMPARE(budgetPeriodFromString(QStringLiteral("weekly"), &ok), BudgetPeriod::Weekly);
        QVERIFY(ok);
        QCOMPARE(budgetPeriodFromString(QStringLiteral("quarterly"), &ok), BudgetPeriod::Monthly);
        QVERIFY(!ok);

        // RecurrenceFrequency
        QCOMPARE(toString(RecurrenceFrequency::Daily), QStringLiteral("daily"));
        QCOMPARE(toString(RecurrenceFrequency::Weekly), QStringLiteral("weekly"));
        QCOMPARE(toString(RecurrenceFrequency::Monthly), QStringLiteral("monthly"));
        QCOMPARE(toString(RecurrenceFrequency::Yearly), QStringLiteral("yearly"));
        QCOMPARE(recurrenceFrequencyFromString(QStringLiteral("daily"), &ok), RecurrenceFrequency::Daily);
        QVERIFY(ok);
        QCOMPARE(recurrenceFrequencyFromString(QStringLiteral("hourly"), &ok), RecurrenceFrequency::Monthly);
        QVERIFY(!ok);

        // ThemeMode
        QCOMPARE(toString(ThemeMode::Light), QStringLiteral("light"));
        QCOMPARE(toString(ThemeMode::Dark), QStringLiteral("dark"));
        QCOMPARE(themeModeFromString(QStringLiteral("dark"), &ok), ThemeMode::Dark);
        QVERIFY(ok);
        QCOMPARE(themeModeFromString(QStringLiteral("neon"), &ok), ThemeMode::Light);
        QVERIFY(!ok);
    }

    void testStructInitialValues()
    {
        const Account account;
        QCOMPARE(account.id, 0);
        QVERIFY(account.name.isEmpty());
        QCOMPARE(account.type, AccountType::Other);
        QCOMPARE(account.initialBalance, qint64(0));
        QCOMPARE(account.currency, QStringLiteral("XOF"));
        QVERIFY(account.color.isEmpty());
        QCOMPARE(account.position, 0);

        const Category category;
        QCOMPARE(category.id, 0);
        QCOMPARE(category.kind, CategoryKind::Both);

        const Transaction tx;
        QCOMPARE(tx.id, 0);
        QCOMPARE(tx.accountId, 0);
        QCOMPARE(tx.categoryId, 0);
        QCOMPARE(tx.kind, TransactionKind::Expense);
        QCOMPARE(tx.amount, qint64(0));
        QVERIFY(!tx.date.isValid());
        QCOMPARE(tx.recurringId, 0);
        QVERIFY(tx.tagIds.isEmpty());

        const Budget budget;
        QCOMPARE(budget.id, 0);
        QCOMPARE(budget.limitAmount, qint64(0));
        QCOMPARE(budget.period, BudgetPeriod::Monthly);
        QCOMPARE(budget.active, true);
        QVERIFY(budget.categoryIds.isEmpty());

        const Tag tag;
        QCOMPARE(tag.id, 0);
        QVERIFY(tag.name.isEmpty());

        const RecurringTransaction recurring;
        QCOMPARE(recurring.id, 0);
        QCOMPARE(recurring.frequency, RecurrenceFrequency::Monthly);
        QVERIFY(!recurring.endDate.isValid());
        QCOMPARE(recurring.active, true);

        const TransactionFilter filter;
        QVERIFY(filter.text.isEmpty());
        QVERIFY(!filter.from.isValid());
        QVERIFY(!filter.to.isValid());
        QCOMPARE(filter.accountId, 0);
        QCOMPARE(filter.categoryId, 0);
        QCOMPARE(filter.kind, -1);
        QCOMPARE(filter.minAmount, qint64(-1));
        QCOMPARE(filter.maxAmount, qint64(-1));
        QCOMPARE(filter.tagId, 0);

        const CategoryTotal catTotal;
        QCOMPARE(catTotal.total, qint64(0));

        const BalancePoint point;
        QCOMPARE(point.balance, qint64(0));

        const BudgetStatus status;
        QCOMPARE(status.spent, qint64(0));
        QCOMPARE(status.percentUsed, 0.0);
        QCOMPARE(status.overLimit, false);

        const MonthlySummary summary;
        QCOMPARE(summary.income, qint64(0));
        QCOMPARE(summary.expenses, qint64(0));
        QCOMPARE(summary.net, qint64(0));

        const ImportResult importResult;
        QCOMPARE(importResult.imported, 0);
        QCOMPARE(importResult.skipped, 0);

        const StockQuote quote;
        QCOMPARE(quote.close, 0.0);
    }
};

QTEST_GUILESS_MAIN(ModelsTest)
#include "tst_models.moc"
