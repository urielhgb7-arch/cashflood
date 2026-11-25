/**
 * @file tst_database.cpp
 * @brief Tests unitaires complets de la couche src/db/ (DatabaseManager et 7 repositories).
 * @author Groupe 08
 */

#include "db/AccountRepository.h"
#include "db/BudgetRepository.h"
#include "db/CategoryRepository.h"
#include "db/DatabaseManager.h"
#include "db/DebtRepository.h"
#include "db/RecurringTransactionRepository.h"
#include "db/SettingsRepository.h"
#include "db/TagRepository.h"
#include "db/TransactionRepository.h"

#include <QtTest>

class DatabaseTest : public QObject
{
    Q_OBJECT

private:
    bool openFreshDb(DatabaseManager &db)
    {
        return db.open(QStringLiteral(":memory:")) && db.createSchema();
    }

private slots:
    void testSchemaMigrationsIdempotentAndResetPreservesSettings()
    {
        DatabaseManager db;
        QVERIFY2(openFreshDb(db), qPrintable(db.lastError()));
        // Deuxième appel idempotent : aucune erreur
        QVERIFY2(db.createSchema(), qPrintable(db.lastError()));

        SettingsRepository settings(db);
        QVERIFY(settings.setValue(QStringLiteral("theme"), QStringLiteral("dark")));
        QCOMPARE(settings.value(QStringLiteral("theme")), QStringLiteral("dark"));

        QVERIFY2(db.loadDemoData(), qPrintable(db.lastError()));
        AccountRepository accounts(db);
        TransactionRepository transactions(db);
        QVERIFY(accounts.findAll().size() >= 4);
        QVERIFY(transactions.find().size() >= 10);

        // Réinitialisation complète (F6) : données vidées, settings conservé, Non catégorisé présent
        QVERIFY2(db.resetAll(), qPrintable(db.lastError()));
        QCOMPARE(accounts.findAll().size(), 0);
        QCOMPARE(transactions.find().size(), 0);
        QCOMPARE(settings.value(QStringLiteral("theme")), QStringLiteral("dark"));

        CategoryRepository categories(db);
        QCOMPARE(categories.findAll().size(), 1);
        QCOMPARE(categories.defaultCategoryId(), 1);
    }

    void testAccountCrudAndReorder()
    {
        DatabaseManager db;
        QVERIFY(openFreshDb(db));
        AccountRepository repo(db);

        Account a1;
        a1.name = QStringLiteral("Banque");
        a1.type = AccountType::Bank;
        a1.initialBalance = 100000;
        a1.position = 0;
        QVERIFY(repo.insert(a1));
        QVERIFY(a1.id > 0);

        Account a2;
        a2.name = QStringLiteral("Portefeuille");
        a2.type = AccountType::Wallet;
        a2.initialBalance = 20000;
        a2.position = 1;
        QVERIFY(repo.insert(a2));

        // Réorganisation : a2 passe avant a1
        QVERIFY(repo.updatePositions({a2.id, a1.id}));
        const QList<Account> ordered = repo.findAll();
        QCOMPARE(ordered.size(), 2);
        QCOMPARE(ordered.at(0).id, a2.id);
        QCOMPARE(ordered.at(1).id, a1.id);

        a1.name = QStringLiteral("Banque Principale");
        QVERIFY(repo.update(a1));
        Account loaded;
        QVERIFY(repo.findById(a1.id, loaded));
        QCOMPARE(loaded.name, QStringLiteral("Banque Principale"));

        QVERIFY(repo.remove(a2.id));
        QCOMPARE(repo.findAll().size(), 1);
    }

    void testCategoryRemoveReassignsTransactionsAndProtectsDefault()
    {
        DatabaseManager db;
        QVERIFY(openFreshDb(db));
        AccountRepository accRepo(db);
        CategoryRepository catRepo(db);
        TransactionRepository txRepo(db);

        // Refus de suppression de la catégorie par défaut
        const int defId = catRepo.defaultCategoryId();
        QVERIFY(!catRepo.remove(defId));
        QVERIFY(!catRepo.lastError().isEmpty());

        Account acc;
        acc.name = QStringLiteral("Compte");
        QVERIFY(accRepo.insert(acc));

        Category food;
        food.name = QStringLiteral("Repas");
        food.kind = CategoryKind::Expense;
        food.color = QStringLiteral("#FF8800");
        QVERIFY(catRepo.insert(food));

        Transaction tx;
        tx.accountId = acc.id;
        tx.categoryId = food.id;
        tx.kind = TransactionKind::Expense;
        tx.amount = 5000;
        tx.date = QDate(2026, 11, 10);
        tx.description = QStringLiteral("Déjeuner");
        QVERIFY(txRepo.insert(tx));

        // La suppression de la catégorie déplace la transaction vers « Non catégorisé »
        QVERIFY2(catRepo.remove(food.id), qPrintable(catRepo.lastError()));
        Transaction reloaded;
        QVERIFY(txRepo.findById(tx.id, reloaded));
        QCOMPARE(reloaded.categoryId, defId);
    }

    void testTransactionsFiltersTagsAndAggregates()
    {
        DatabaseManager db;
        QVERIFY(openFreshDb(db));
        AccountRepository accRepo(db);
        CategoryRepository catRepo(db);
        TagRepository tagRepo(db);
        TransactionRepository txRepo(db);

        Account acc;
        acc.name = QStringLiteral("Courant");
        acc.initialBalance = 100000;
        QVERIFY(accRepo.insert(acc));

        Category catFood;
        catFood.name = QStringLiteral("Alimentation");
        catFood.kind = CategoryKind::Expense;
        catFood.color = QStringLiteral("#F97316");
        QVERIFY(catRepo.insert(catFood));

        Category catSalary;
        catSalary.name = QStringLiteral("Salaire");
        catSalary.kind = CategoryKind::Income;
        catSalary.color = QStringLiteral("#10B981");
        QVERIFY(catRepo.insert(catSalary));

        Tag tagPro;
        tagPro.name = QStringLiteral("Pro");
        tagPro.color = QStringLiteral("#2563EB");
        QVERIFY(tagRepo.insert(tagPro));

        Transaction t1;
        t1.accountId = acc.id;
        t1.categoryId = catSalary.id;
        t1.kind = TransactionKind::Income;
        t1.amount = 200000;
        t1.date = QDate(2026, 10, 5);
        t1.description = QStringLiteral("Virement salaire");
        t1.tagIds = {tagPro.id};

        Transaction t2;
        t2.accountId = acc.id;
        t2.categoryId = catFood.id;
        t2.kind = TransactionKind::Expense;
        t2.amount = 15000;
        t2.date = QDate(2026, 11, 8);
        t2.description = QStringLiteral("Courses marché");

        QVERIFY2(txRepo.insertMany({t1, t2}), qPrintable(txRepo.lastError()));

        // Filtre par étiquette
        TransactionFilter tagFilter;
        tagFilter.tagId = tagPro.id;
        const QList<Transaction> proTxs = txRepo.find(tagFilter);
        QCOMPARE(proTxs.size(), 1);
        QCOMPARE(proTxs.at(0).description, QStringLiteral("Virement salaire"));

        // Totaux et historique de solde
        QCOMPARE(txRepo.total(acc.id, TransactionKind::Income), qint64(200000));
        QCOMPARE(txRepo.total(acc.id, TransactionKind::Expense), qint64(15000));
        QCOMPARE(txRepo.totalExpenses({catFood.id}, QDate(2026, 11, 1), QDate(2026, 11, 30)), qint64(15000));

        const QList<CategoryTotal> catTotals =
            txRepo.totalsByCategory(TransactionKind::Expense, QDate(2026, 11, 1), QDate(2026, 11, 30));
        QCOMPARE(catTotals.size(), 1);
        QCOMPARE(catTotals.at(0).total, qint64(15000));

        const QList<BalancePoint> history =
            txRepo.balanceHistory(acc.id, QDate(2026, 10, 1), QDate(2026, 11, 30));
        QCOMPARE(history.size(), 2);
        QCOMPARE(history.at(0).balance, qint64(300000)); // 100k + 200k en octobre
        QCOMPARE(history.at(1).balance, qint64(285000)); // 300k - 15k en novembre
    }

    void testBudgetsAndRecurringRepositories()
    {
        DatabaseManager db;
        QVERIFY(openFreshDb(db));
        AccountRepository accRepo(db);
        CategoryRepository catRepo(db);
        BudgetRepository budgetRepo(db);
        RecurringTransactionRepository recRepo(db);

        Account acc;
        acc.name = QStringLiteral("Banque");
        QVERIFY(accRepo.insert(acc));

        Category cat;
        cat.name = QStringLiteral("Loyer");
        cat.kind = CategoryKind::Expense;
        QVERIFY(catRepo.insert(cat));

        Budget b;
        b.name = QStringLiteral("Plafond Loyer");
        b.limitAmount = 100000;
        b.period = BudgetPeriod::Monthly;
        b.startDate = QDate(2026, 11, 1);
        b.categoryIds = {cat.id};
        QVERIFY(budgetRepo.insert(b));
        QVERIFY(b.id > 0);

        Budget loaded;
        QVERIFY(budgetRepo.findById(b.id, loaded));
        QCOMPARE(loaded.categoryIds, QList<int>({cat.id}));
        QCOMPARE(loaded.period, BudgetPeriod::Monthly);

        RecurringTransaction rec;
        rec.accountId = acc.id;
        rec.categoryId = cat.id;
        rec.kind = TransactionKind::Expense;
        rec.amount = 90000;
        rec.description = QStringLiteral("Loyer auto");
        rec.frequency = RecurrenceFrequency::Monthly;
        rec.nextDue = QDate(2026, 11, 1);
        rec.active = true;
        QVERIFY(recRepo.insert(rec));
        QCOMPARE(recRepo.findDue(QDate(2026, 11, 20)).size(), 1);
        QCOMPARE(recRepo.findDue(QDate(2026, 10, 31)).size(), 0);

        DebtRepository debtRepo(db);
        Debt debt;
        debt.title = QStringLiteral("Crédit équipement");
        debt.counterparty = QStringLiteral("Banque");
        debt.kind = DebtKind::Payable;
        debt.totalAmount = 200000;
        debt.paidAmount = 50000;
        debt.createdDate = QDate(2026, 11, 1);
        debt.dueDate = QDate(2026, 12, 15);
        QVERIFY(debtRepo.insert(debt));
        QVERIFY(debt.id > 0);
        Debt loadedDebt;
        QVERIFY(debtRepo.findById(debt.id, loadedDebt));
        QCOMPARE(loadedDebt.remainingAmount(), static_cast<qint64>(150000));
        QCOMPARE(debtRepo.findAll().size(), 1);
    }
};

QTEST_GUILESS_MAIN(DatabaseTest)
#include "tst_database.moc"
