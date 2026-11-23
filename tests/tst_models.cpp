/**
 * @file tst_models.cpp
 * @brief Tests unitaires des énumérations et des structures de données de src/models/.
 * @author Groupe 08
 */

#include "models/Account.h"
#include "models/Budget.h"
#include "models/Category.h"
#include "models/Enums.h"
#include "models/Transaction.h"
#include "models/TransactionFilter.h"

#include <QtTest>

/**
 * @brief Vérifie les conversions aller-retour des énumérations, le comportement sur texte inconnu
 *        et les valeurs initiales de toutes les structures du modèle.
 */
class ModelsTest : public QObject
{
    Q_OBJECT

private slots:
    /**
     * @brief Vérifie que chaque valeur de AccountType se convertit en texte SQLite et revient identique.
     */
    void testAccountTypeRoundTripAndUnknown()
    {
        // Vérification explicite des textes stockés en base pour chaque type de compte
        QCOMPARE(toString(AccountType::MobileMoney), QStringLiteral("mobile_money"));
        QCOMPARE(toString(AccountType::Savings), QStringLiteral("savings"));
        QCOMPARE(toString(AccountType::Wallet), QStringLiteral("wallet"));
        QCOMPARE(toString(AccountType::Bank), QStringLiteral("bank"));
        QCOMPARE(toString(AccountType::Other), QStringLiteral("other"));

        // Aller-retour complet sur les 5 valeurs de l'énumération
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

        // Un texte inconnu doit signaler ok = false et replier sur AccountType::Other
        bool okUnknown = true;
        QCOMPARE(accountTypeFromString(QStringLiteral("crypto_unknown"), &okUnknown),
                 AccountType::Other);
        QVERIFY(!okUnknown);
    }

    /**
     * @brief Vérifie que chaque valeur de CategoryKind se convertit en texte SQLite et revient identique.
     */
    void testCategoryKindRoundTripAndUnknown()
    {
        // Vérification des chaînes attendues par la contrainte CHECK de la table categories
        QCOMPARE(toString(CategoryKind::Income), QStringLiteral("income"));
        QCOMPARE(toString(CategoryKind::Expense), QStringLiteral("expense"));
        QCOMPARE(toString(CategoryKind::Both), QStringLiteral("both"));

        // Aller-retour complet sur les 3 valeurs de CategoryKind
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

        // Un texte inconnu ou vide doit mettre ok = false et renvoyer CategoryKind::Both
        bool okUnknown = true;
        QCOMPARE(categoryKindFromString(QStringLiteral("invalid_kind"), &okUnknown),
                 CategoryKind::Both);
        QVERIFY(!okUnknown);
    }

    /**
     * @brief Vérifie que chaque valeur de TransactionKind se convertit en texte SQLite et revient identique.
     */
    void testTransactionKindRoundTripAndUnknown()
    {
        // Vérification des deux seules chaînes autorisées dans la table transactions
        QCOMPARE(toString(TransactionKind::Income), QStringLiteral("income"));
        QCOMPARE(toString(TransactionKind::Expense), QStringLiteral("expense"));

        // Aller-retour sur Income et Expense
        const TransactionKind allKinds[] = {
            TransactionKind::Income,
            TransactionKind::Expense};

        for (TransactionKind kind : allKinds) {
            bool ok = false;
            const TransactionKind parsed = transactionKindFromString(toString(kind), &ok);
            QVERIFY(ok);
            QCOMPARE(parsed, kind);
        }

        // "both" n'est pas valide pour une transaction : doit signaler ok = false et replier sur Expense
        bool okUnknown = true;
        QCOMPARE(transactionKindFromString(QStringLiteral("both"), &okUnknown),
                 TransactionKind::Expense);
        QVERIFY(!okUnknown);
    }

    /**
     * @brief Vérifie que toutes les structures de données possèdent les valeurs initiales du contrat.
     */
    void testStructInitialValues()
    {
        // Valeurs par défaut d'un compte non encore inséré en base
        const Account account;
        QCOMPARE(account.id, 0);
        QVERIFY(account.name.isEmpty());
        QCOMPARE(account.type, AccountType::Other);
        QCOMPARE(account.initialBalance, qint64(0));
        QCOMPARE(account.currency, QStringLiteral("XOF"));
        QVERIFY(account.color.isEmpty());
        QCOMPARE(account.position, 0);

        // Valeurs par défaut d'une catégorie
        const Category category;
        QCOMPARE(category.id, 0);
        QVERIFY(category.name.isEmpty());
        QCOMPARE(category.kind, CategoryKind::Both);
        QVERIFY(category.color.isEmpty());
        QVERIFY(category.icon.isEmpty());

        // Valeurs par défaut d'une transaction
        const Transaction tx;
        QCOMPARE(tx.id, 0);
        QCOMPARE(tx.accountId, 0);
        QCOMPARE(tx.categoryId, 0);
        QCOMPARE(tx.kind, TransactionKind::Expense);
        QCOMPARE(tx.amount, qint64(0));
        QVERIFY(!tx.date.isValid());
        QVERIFY(tx.description.isEmpty());

        // Valeurs par défaut d'un budget
        const Budget budget;
        QCOMPARE(budget.id, 0);
        QVERIFY(budget.name.isEmpty());
        QCOMPARE(budget.limitAmount, qint64(0));
        QCOMPARE(budget.period, QStringLiteral("monthly"));
        QVERIFY(!budget.startDate.isValid());
        QCOMPARE(budget.active, true);
        QVERIFY(budget.categoryIds.isEmpty());

        // Valeurs sentinelles par défaut d'un filtre de recherche de transactions
        const TransactionFilter filter;
        QVERIFY(filter.text.isEmpty());
        QVERIFY(!filter.fromDate.isValid());
        QVERIFY(!filter.toDate.isValid());
        QCOMPARE(filter.accountId, 0);
        QCOMPARE(filter.categoryId, 0);
        QCOMPARE(filter.kind, -1);
        QCOMPARE(filter.minAmount, qint64(-1));
        QCOMPARE(filter.maxAmount, qint64(-1));
    }
};

QTEST_GUILESS_MAIN(ModelsTest)
#include "tst_models.moc"
