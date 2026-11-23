/**
 * @file tst_qtmodels.cpp
 * @brief Tests unitaires des 8 modèles Qt de src/qtmodels/ (rafraîchissement, tri proxy, drag-and-drop).
 * @author Groupe 08
 */

#include "qtmodels/AccountListModel.h"
#include "qtmodels/BudgetTableModel.h"
#include "qtmodels/CategoryTableModel.h"
#include "qtmodels/QuoteTableModel.h"
#include "qtmodels/RecurringTableModel.h"
#include "qtmodels/TagListModel.h"
#include "qtmodels/TransactionFilterProxyModel.h"
#include "qtmodels/TransactionTableModel.h"
#include "services/AppContext.h"

#include <QtTest>

class QtModelsTest : public QObject
{
    Q_OBJECT

private slots:
    void testAllModelsPopulateAndFilter()
    {
        AppContext ctx;
        QVERIFY(ctx.initialize(QStringLiteral(":memory:")));
        QVERIFY(ctx.loadDemoData());

        TransactionTableModel txModel(ctx);
        QVERIFY(txModel.rowCount() >= 10);
        QCOMPARE(txModel.columnCount(), 6);

        // Tri et recherche rapide via TransactionFilterProxyModel
        TransactionFilterProxyModel proxy;
        proxy.setSourceModel(&txModel);
        proxy.setQuickText(QStringLiteral("loyer"));
        QCOMPARE(proxy.rowCount(), 2);

        proxy.setQuickText(QString());
        proxy.sort(TransactionTableModel::AmountColumn, Qt::DescendingOrder);
        const QVariant topAmount = proxy.data(proxy.index(0, TransactionTableModel::AmountColumn));
        QVERIFY(topAmount.toString().startsWith(QLatin1Char('+')));

        // Réorganisation des comptes via AccountListModel::moveRows
        AccountListModel accModel(ctx);
        QVERIFY(accModel.rowCount() >= 4);
        const int firstIdBefore = accModel.accountAt(0).id;
        const int secondIdBefore = accModel.accountAt(1).id;
        QVERIFY(accModel.moveRows(QModelIndex(), 0, 1, QModelIndex(), 2));
        QCOMPARE(accModel.accountAt(0).id, secondIdBefore);
        QCOMPARE(accModel.accountAt(1).id, firstIdBefore);

        // Autres modèles Qt
        CategoryTableModel catModel(ctx);
        QVERIFY(catModel.rowCount() >= 7);

        BudgetTableModel budgetModel(ctx);
        budgetModel.setReferenceDate(QDate(2026, 11, 15));
        QCOMPARE(budgetModel.rowCount(), 3);
        QVERIFY(budgetModel.statusAt(0).overLimit); // Budget Alimentation (48 500 > 45 000)

        TagListModel tagModel(ctx);
        QCOMPARE(tagModel.rowCount(), 4);

        RecurringTableModel recModel(ctx);
        QCOMPARE(recModel.rowCount(), 2);

        QuoteTableModel quoteModel;
        StockQuote q;
        q.symbol = QStringLiteral("AAPL");
        q.date = QDate(2026, 11, 20);
        q.close = 235.60;
        quoteModel.setQuotes({q});
        QCOMPARE(quoteModel.rowCount(), 1);
        QCOMPARE(quoteModel.data(quoteModel.index(0, 2)).toString(), QStringLiteral("235.60"));
    }
};

QTEST_MAIN(QtModelsTest)
#include "tst_qtmodels.moc"
