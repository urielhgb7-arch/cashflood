/**
 * @file tst_services.cpp
 * @brief Tests unitaires complets de la couche métier src/services/ (socle F1-F6 + bonus B1-B7).
 * @author Groupe 08
 */

#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/BudgetService.h"
#include "services/CategoryService.h"
#include "services/DebtService.h"
#include "services/FileQuoteProvider.h"
#include "services/HttpQuoteProvider.h"
#include "services/ImportExportService.h"
#include "services/RecurrenceService.h"
#include "services/ReportService.h"
#include "services/SettingsService.h"
#include "services/StatisticsService.h"
#include "services/StockService.h"
#include "services/TagService.h"
#include "services/TransactionService.h"
#include "services/TransferService.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

class ServicesTest : public QObject
{
    Q_OBJECT

private slots:
    void testAccountBalancesAndProtectedDelete()
    {
        AppContext ctx;
        QVERIFY2(ctx.initialize(QStringLiteral(":memory:")), qPrintable(ctx.lastError()));

        Account acc;
        acc.name = QStringLiteral("Compte Principal");
        acc.initialBalance = 50000;
        QVERIFY(ctx.accounts().create(acc));

        Category catSal;
        catSal.name = QStringLiteral("Salaire");
        catSal.kind = CategoryKind::Income;
        QVERIFY(ctx.categories().create(catSal));

        Category catFood;
        catFood.name = QStringLiteral("Repas");
        catFood.kind = CategoryKind::Expense;
        QVERIFY(ctx.categories().create(catFood));

        // Validation : revenu interdit dans une catégorie de dépense
        Transaction invalidTx;
        invalidTx.accountId = acc.id;
        invalidTx.categoryId = catFood.id;
        invalidTx.kind = TransactionKind::Income;
        invalidTx.amount = 1000;
        invalidTx.date = QDate(2026, 11, 1);
        QVERIFY(!ctx.transactions().add(invalidTx));

        Transaction inc;
        inc.accountId = acc.id;
        inc.categoryId = catSal.id;
        inc.kind = TransactionKind::Income;
        inc.amount = 100000;
        inc.date = QDate(2026, 11, 2);
        QVERIFY(ctx.transactions().add(inc));

        Transaction exp;
        exp.accountId = acc.id;
        exp.categoryId = catFood.id;
        exp.kind = TransactionKind::Expense;
        exp.amount = 25000;
        exp.date = QDate(2026, 11, 5);
        QVERIFY(ctx.transactions().add(exp));

        QCOMPARE(ctx.accounts().balanceOf(acc.id), qint64(125000));
        QCOMPARE(ctx.accounts().totalBalance(), qint64(125000));
        qint64 avail = 0;
        QVERIFY(ctx.accounts().canAfford(acc.id, 125000, 0, &avail));
        QCOMPARE(avail, qint64(125000));
        QVERIFY(!ctx.accounts().canAfford(acc.id, 130000, 0, &avail));
        // En modification de exp (25000), le disponible réel redevient 150000
        QVERIFY(ctx.accounts().canAfford(acc.id, 145000, exp.id, &avail));
        QCOMPARE(avail, qint64(150000));

        // Suppression refusée tant que deleteTransactions == false
        QVERIFY(!ctx.accounts().remove(acc.id, false));
        QVERIFY(ctx.accounts().remove(acc.id, true));
        QCOMPARE(ctx.accounts().findAll().size(), 0);
    }

    void testBudgetStatusAndExceededSignal()
    {
        AppContext ctx;
        QVERIFY(ctx.initialize(QStringLiteral(":memory:")));

        Account acc;
        acc.name = QStringLiteral("Courant");
        QVERIFY(ctx.accounts().create(acc));

        Category cat;
        cat.name = QStringLiteral("Sorties");
        cat.kind = CategoryKind::Expense;
        QVERIFY(ctx.categories().create(cat));

        Budget b;
        b.name = QStringLiteral("Plafond Sorties");
        b.limitAmount = 20000;
        b.period = BudgetPeriod::Monthly;
        b.startDate = QDate(2026, 11, 1);
        b.categoryIds = {cat.id};
        QVERIFY(ctx.budgets().create(b));

        QSignalSpy spy(&ctx.budgets(), &BudgetService::budgetExceeded);

        Transaction tx;
        tx.accountId = acc.id;
        tx.categoryId = cat.id;
        tx.kind = TransactionKind::Expense;
        tx.amount = 25000;
        tx.date = QDate(2026, 11, 12);
        QVERIFY(ctx.transactions().add(tx));

        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.at(0).at(0).toInt(), b.id);

        const BudgetStatus st = ctx.budgets().status(b.id, QDate(2026, 11, 15));
        QCOMPARE(st.spent, qint64(25000));
        QVERIFY(st.overLimit);
        QCOMPARE(st.percentUsed, 1.25);
    }

    void testRecurrenceCatchUpAndMonthEndHandling()
    {
        // Vérifie la gestion des fins de mois (31 janvier -> 28 février en année non bissextile)
        QCOMPARE(RecurrenceService::nextOccurrence(QDate(2026, 1, 31), RecurrenceFrequency::Monthly),
                 QDate(2026, 2, 28));

        AppContext ctx;
        QVERIFY(ctx.initialize(QStringLiteral(":memory:")));

        Account acc;
        acc.name = QStringLiteral("Banque");
        QVERIFY(ctx.accounts().create(acc));

        Category cat;
        cat.name = QStringLiteral("Abonnement");
        cat.kind = CategoryKind::Expense;
        QVERIFY(ctx.categories().create(cat));

        RecurringTransaction rec;
        rec.accountId = acc.id;
        rec.categoryId = cat.id;
        rec.kind = TransactionKind::Expense;
        rec.amount = 5000;
        rec.description = QStringLiteral("Internet fibre");
        rec.frequency = RecurrenceFrequency::Monthly;
        rec.nextDue = QDate(2026, 9, 1);
        rec.endDate = QDate(2026, 11, 1);
        rec.active = true;
        QVERIFY(ctx.recurrences().create(rec));

        // Doit générer 3 occurrences : sept, oct, nov, puis désactiver la règle (endDate atteinte)
        const int created = ctx.recurrences().generateDue(QDate(2026, 11, 20));
        QCOMPARE(created, 3);
        QCOMPARE(ctx.transactions().search().size(), 3);
        QCOMPARE(ctx.recurrences().findAll().first().active, false);
    }

    void testCsvJsonImportExportAndPdfReport()
    {
        AppContext ctx;
        QVERIFY(ctx.initialize(QStringLiteral(":memory:")));
        QVERIFY(ctx.loadDemoData());

        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const QString csvPath = dir.filePath(QStringLiteral("export.csv"));
        QVERIFY2(ctx.importExport().exportCsv(csvPath), qPrintable(ctx.importExport().lastError()));
        QVERIFY(QFile::exists(csvPath));

        const QString jsonPath = dir.filePath(QStringLiteral("export.json"));
        QVERIFY2(ctx.importExport().exportJson(jsonPath), qPrintable(ctx.importExport().lastError()));
        QVERIFY(QFile::exists(jsonPath));

        // Test d'import CSV contenant 1 ligne valide et 1 ligne invalide
        const QString mixedCsvPath = dir.filePath(QStringLiteral("mixed.csv"));
        {
            QFile f(mixedCsvPath);
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
            f.write("date;compte;categorie;type;montant;description\n"
                    "2026-11-21;Compte Courant;Alimentation;expense;4500;Achat fruits\n"
                    "date-invalide;Compte Courant;Alimentation;expense;-10;Ligne cassee\n");
        }
        const int targetAccountId = ctx.accounts().findAll().first().id;
        const ImportResult res = ctx.importExport().importCsv(mixedCsvPath, targetAccountId);
        QCOMPARE(res.imported, 1);
        QCOMPARE(res.skipped, 1);
        QCOMPARE(res.errors.size(), 1);

        // Export PDF mensuel (B6)
        const QString pdfPath = dir.filePath(QStringLiteral("rapport_2026_11.pdf"));
        QVERIFY2(ctx.reports().exportMonthlyPdf(QDate(2026, 11, 1), pdfPath),
                 qPrintable(ctx.reports().lastError()));
        QVERIFY(QFileInfo(pdfPath).size() > 1000);

        // Export PDF personnalisé sur plage + compte ciblé
        const QString periodPdfPath = dir.filePath(QStringLiteral("rapport_compte_periode.pdf"));
        QVERIFY2(ctx.reports().exportPeriodPdf(QDate(2026, 11, 1),
                                               QDate(2026, 11, 30),
                                               periodPdfPath,
                                               targetAccountId,
                                               QStringLiteral("Compte Courant")),
                 qPrintable(ctx.reports().lastError()));
        QVERIFY(QFileInfo(periodPdfPath).size() > 1000);
        const MonthlySummary accSummary = ctx.statistics().periodSummary(QDate(2026, 11, 1),
                                                                         QDate(2026, 11, 30),
                                                                         targetAccountId);
        QVERIFY(accSummary.expenses >= 4500);

        // Vérifie qu'aucun compte démo n'est négatif et que dailyCashFlow sépare gains/dépenses
        for (const Account &demoAcc : ctx.accounts().findAll()) {
            QVERIFY(ctx.accounts().rawBalanceOf(demoAcc.id) >= 0);
            QVERIFY(ctx.accounts().balanceOf(demoAcc.id) >= 0);
        }
        const QMap<QDate, DailyCashFlow> flow = ctx.statistics().dailyCashFlow(QDate(2026, 11, 1), QDate(2026, 11, 30));
        QCOMPARE(flow.value(QDate(2026, 11, 1)).income, qint64(350000));
        QCOMPARE(flow.value(QDate(2026, 11, 3)).expenses, qint64(95000));
    }

    void testSettingsAndOfflineStockQuotes()
    {
        AppContext ctx;
        QVERIFY(ctx.initialize(QStringLiteral(":memory:")));

        QSignalSpy themeSpy(&ctx.settings(), &SettingsService::themeModeChanged);
        QVERIFY(ctx.settings().setThemeMode(ThemeMode::Dark));
        QCOMPARE(ctx.settings().themeMode(), ThemeMode::Dark);
        QCOMPARE(themeSpy.count(), 1);

        // Vérification hors ligne du fournisseur local FileQuoteProvider
        FileQuoteProvider localProvider;
        StockService stockService(&localProvider, &ctx.settings());
        QSignalSpy stockSpy(&stockService, &StockService::quotesUpdated);
        stockService.refresh(QStringLiteral("AAPL"));
        QCOMPARE(stockSpy.count(), 1);
        QVERIFY(stockService.quotes(QStringLiteral("AAPL")).size() >= 5);

        // Vérification du parseur JSON Yahoo Finance (cotations réelles OHLC + découpage 1h)
        const QByteArray sampleYahoo =
            "{\"chart\":{\"result\":[{\"meta\":{\"symbol\":\"AAPL\"},"
            "\"timestamp\":[1730419200,1730422800,1730424600],"
            "\"indicators\":{\"quote\":[{\"open\":[220.0,224.0,226.0],"
            "\"high\":[225.0,228.0,230.0],\"low\":[219.5,223.0,225.0],"
            "\"close\":[224.0,226.0,229.5]}]}}]}}";
        const QList<StockQuote> parsed =
            HttpQuoteProvider::parseYahooChartJson(sampleYahoo, QStringLiteral("AAPL"), StockTimeframe::Days30);
        QCOMPARE(parsed.size(), 3);
        QCOMPARE(parsed.at(0).symbol, QStringLiteral("AAPL"));
        QCOMPARE(parsed.at(0).open, 220.0);
        QCOMPARE(parsed.at(0).high, 225.0);
        QCOMPARE(parsed.at(0).low, 219.5);
        QCOMPARE(parsed.at(0).close, 224.0);

        const QList<StockQuote> parsedHour =
            HttpQuoteProvider::parseYahooChartJson(sampleYahoo, QStringLiteral("AAPL"), StockTimeframe::Hour1);
        QCOMPARE(parsedHour.size(), 2);

        // Vérification du parseur BRVM (RichBourse) et conversion en devise cible
        const QByteArray sampleBrvm =
            "series: [{ name: \"SONATEL (FCFA)\", data: [[1763942400000,3800],[1764028800000,3890]] }]"
            "<table><tr><td>Ouverture (FCFA)</td><td>3 850</td></tr>"
            "<tr><td>Plus haut (FCFA)</td><td>4 000</td></tr>"
            "<tr><td>Plus bas (FCFA)</td><td>3 820</td></tr>"
            "<tr><td>Clôture jour (FCFA)</td><td>3 890</td></tr></table>";
        const QList<StockQuote> brvmQuotes =
            HttpQuoteProvider::parseRichBourseHtml(sampleBrvm, QStringLiteral("SNTS.BRVM"), StockTimeframe::Days30);
        QCOMPARE(brvmQuotes.size(), 2);
        QCOMPARE(brvmQuotes.last().currency, QStringLiteral("XOF"));
        QCOMPARE(brvmQuotes.last().open, 3850.0);
        QCOMPARE(brvmQuotes.last().high, 4000.0);
        QCOMPARE(brvmQuotes.last().low, 3820.0);
        QCOMPARE(brvmQuotes.last().close, 3890.0);

        QVERIFY(StockService::marketCatalog().size() >= 20);
        stockService.setDisplayCurrency(QStringLiteral("EUR"));
        QCOMPARE(stockService.displayCurrency(), QStringLiteral("EUR"));
        QVERIFY(stockService.conversionRate(QStringLiteral("EUR"), QStringLiteral("XOF")) > 600.0);
    }

    void testDebtsSettlementAndNotificationsSetting()
    {
        AppContext ctx;
        QVERIFY(ctx.initialize(QStringLiteral(":memory:")));
        QVERIFY(ctx.settings().desktopNotificationsEnabled());
        QVERIFY(ctx.settings().setDesktopNotificationsEnabled(false));
        QVERIFY(!ctx.settings().desktopNotificationsEnabled());
        QVERIFY(ctx.settings().setDesktopNotificationsEnabled(true));

        Account acc;
        acc.name = QStringLiteral("Compte Principal");
        acc.type = AccountType::Bank;
        acc.initialBalance = 300000;
        QVERIFY(ctx.accounts().create(acc));

        Debt debt;
        debt.title = QStringLiteral("Remboursement prêt");
        debt.counterparty = QStringLiteral("Ali");
        debt.kind = DebtKind::Payable;
        debt.totalAmount = 100000;
        debt.dueDate = QDate::currentDate().addDays(2);
        QVERIFY(ctx.debts().add(debt));
        QCOMPARE(ctx.debts().summary().totalPayableRemaining, static_cast<qint64>(100000));
        QCOMPARE(ctx.debts().dueSoonOrOverdue(QDate::currentDate(), 3).size(), 1);

        QSignalSpy settledSpy(&ctx.debts(), &DebtService::debtSettled);
        QVERIFY(ctx.debts().recordPayment(debt.id, 40000, acc.id));
        QCOMPARE(ctx.accounts().balanceOf(acc.id), static_cast<qint64>(260000));
        QCOMPARE(ctx.debts().summary().totalPayableRemaining, static_cast<qint64>(60000));
        QCOMPARE(settledSpy.count(), 0);

        QVERIFY(ctx.debts().recordPayment(debt.id, 60000, acc.id));
        QCOMPARE(ctx.accounts().balanceOf(acc.id), static_cast<qint64>(200000));
        QCOMPARE(ctx.debts().summary().totalPayableRemaining, static_cast<qint64>(0));
        QCOMPARE(settledSpy.count(), 1);

        // Prêt reçu créditant directement un compte (l'argent tombe dans le compte)
        Debt incomingLoan;
        incomingLoan.title = QStringLiteral("Prêt familial");
        incomingLoan.counterparty = QStringLiteral("Famille");
        incomingLoan.kind = DebtKind::Payable;
        incomingLoan.totalAmount = 50000;
        QVERIFY(ctx.debts().addWithInitialMovement(incomingLoan, DebtInitialImpact::CreditAccount, acc.id));
        QCOMPARE(ctx.accounts().balanceOf(acc.id), static_cast<qint64>(250000));

        // Prêt accordé imputé en dépense sur un compte
        Debt outgoingLoan;
        outgoingLoan.title = QStringLiteral("Prêt ami");
        outgoingLoan.counterparty = QStringLiteral("Ali");
        outgoingLoan.kind = DebtKind::Receivable;
        outgoingLoan.totalAmount = 30000;
        QVERIFY(ctx.debts().addWithInitialMovement(outgoingLoan, DebtInitialImpact::ExpenseAccount, acc.id));
        QCOMPARE(ctx.accounts().balanceOf(acc.id), static_cast<qint64>(220000));
    }

    void testV3PinBucketsRulesAndAnalytics()
    {
        AppContext ctx;
        QVERIFY(ctx.initialize(QStringLiteral(":memory:")));

        // 1. Mode discret et PIN local sale
        QVERIFY(!ctx.settings().privacyModeEnabled());
        QVERIFY(ctx.settings().setPrivacyModeEnabled(true));
        QVERIFY(ctx.settings().privacyModeEnabled());

        QVERIFY(!ctx.settings().hasPinLock());
        QVERIFY(!ctx.settings().setPinCode(QStringLiteral("12")));
        QVERIFY(ctx.settings().setPinCode(QStringLiteral("4589")));
        QVERIFY(ctx.settings().hasPinLock());
        QVERIFY(ctx.settings().verifyPinCode(QStringLiteral("4589")));
        QVERIFY(!ctx.settings().verifyPinCode(QStringLiteral("0000")));
        QVERIFY(ctx.settings().clearPinCode());
        QVERIFY(!ctx.settings().hasPinLock());

        // 2. Tirelires Actives
        QList<SavingsBucket> buckets = {
            {QStringLiteral("Fonds d'urgence"), 500000, 125000}
        };
        QVERIFY(ctx.settings().saveSavingsBuckets(buckets));
        const QList<SavingsBucket> loadedBuckets = ctx.settings().savingsBuckets();
        QCOMPARE(loadedBuckets.size(), 1);
        QCOMPARE(loadedBuckets.first().name, QStringLiteral("Fonds d'urgence"));
        QCOMPARE(loadedBuckets.first().currentAmount, static_cast<qint64>(125000));

        // 3. Regles auto-categorisation
        QList<AutoCategoryRule> rules = {
            {QStringLiteral("SENELEC"), 3}
        };
        QVERIFY(ctx.settings().saveAutoCategoryRules(rules));
        QCOMPARE(ctx.settings().matchCategoryForDescription(QStringLiteral("Facture Senelec Dec")), 3);
        QCOMPARE(ctx.settings().matchCategoryForDescription(QStringLiteral("Autre depense")), 0);

        // 4. Heatmap quotidienne, Safe-to-Spend & Score sante
        Account acc;
        acc.name = QStringLiteral("Courant");
        acc.type = AccountType::Bank;
        acc.initialBalance = 300000;
        QVERIFY(ctx.accounts().create(acc));

        Transaction tx;
        tx.accountId = acc.id;
        tx.categoryId = ctx.categories().defaultCategoryId();
        tx.kind = TransactionKind::Expense;
        tx.amount = 15000;
        tx.date = QDate(2026, 12, 8);
        tx.description = QStringLiteral("Courses");
        QVERIFY(ctx.transactions().add(tx));

        const QMap<QDate, qint64> daily =
            ctx.statistics().dailyExpenses(QDate(2026, 12, 1), QDate(2026, 12, 31));
        QCOMPARE(daily.value(QDate(2026, 12, 8)), static_cast<qint64>(15000));
        QVERIFY(ctx.statistics().safeToSpendDaily(300000, 50000, QDate(2026, 12, 8)) > 0);
        const int score = ctx.statistics().financialHealthScore(QDate(2026, 12, 8), 300000, 0, 0);
        QVERIFY(score >= 0 && score <= 100);

        // 5. Organisation Pole Crypto dans StockService
        bool hasCryptoMajors = false;
        for (const MarketAsset &a : StockService::marketCatalog()) {
            if (a.symbol == QStringLiteral("BTC-USD") && a.market == QStringLiteral("Crypto - Majeurs")) {
                hasCryptoMajors = true;
            }
        }
        QVERIFY(hasCryptoMajors);
    }

    void testManualAndAutomaticAccountTransfers()
    {
        AppContext ctx;
        QVERIFY(ctx.initialize(QStringLiteral(":memory:")));

        QVERIFY(ctx.settings().setThemePreset(QStringLiteral("sapphire")));
        QCOMPARE(ctx.settings().themePreset(), QStringLiteral("sapphire"));
        QVERIFY(ctx.settings().setGrainLevel(2));
        QCOMPARE(ctx.settings().grainLevel(), 2);

        Account src;
        src.name = QStringLiteral("Courant");
        src.type = AccountType::Bank;
        src.initialBalance = 200000;
        QVERIFY(ctx.accounts().create(src));

        Account dst;
        dst.name = QStringLiteral("Épargne");
        dst.type = AccountType::Savings;
        dst.initialBalance = 50000;
        QVERIFY(ctx.accounts().create(dst));

        // Transfert manuel valide
        QVERIFY(ctx.transfers().executeTransfer(
            src.id, dst.id, 60000, QDate(2026, 12, 11), QStringLiteral("Épargne mensuelle")));
        QCOMPARE(ctx.accounts().balanceOf(src.id), static_cast<qint64>(140000));
        QCOMPARE(ctx.accounts().balanceOf(dst.id), static_cast<qint64>(110000));
        QCOMPARE(ctx.accounts().totalBalance(), static_cast<qint64>(250000));

        // Les virements ne gonflent pas les dépenses statistiques
        const MonthlySummary summary = ctx.statistics().monthlySummary(QDate(2026, 12, 1));
        QCOMPARE(summary.expenses, static_cast<qint64>(0));

        // Garde solde négatif : refus si montant > disponible
        QVERIFY(!ctx.transfers().executeTransfer(src.id, dst.id, 999999, QDate(2026, 12, 11), QStringLiteral("Trop")));
        QCOMPARE(ctx.accounts().balanceOf(src.id), static_cast<qint64>(140000));

        // Transfert automatique planifié avec génération due
        RecurringTransfer autoTrf;
        autoTrf.fromAccountId = src.id;
        autoTrf.toAccountId = dst.id;
        autoTrf.amount = 20000;
        autoTrf.description = QStringLiteral("Virement auto hebdo");
        autoTrf.frequency = RecurrenceFrequency::Weekly;
        autoTrf.nextDue = QDate(2026, 12, 1);
        autoTrf.endDate = QDate(2026, 12, 15);
        autoTrf.active = true;
        QVERIFY(ctx.transfers().createAutoTransfer(autoTrf));

        const int ran = ctx.transfers().generateDue(QDate(2026, 12, 10));
        QCOMPARE(ran, 2); // 1er déc et 8 déc
        QCOMPARE(ctx.accounts().balanceOf(src.id), static_cast<qint64>(100000));
        QCOMPARE(ctx.accounts().balanceOf(dst.id), static_cast<qint64>(150000));
    }
};

QTEST_MAIN(ServicesTest)
#include "tst_services.moc"
