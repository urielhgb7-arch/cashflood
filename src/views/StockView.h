/**
 * @file StockView.h
 * @brief Vue de suivi des valeurs boursières (liste suivie, tableau et courbe Qt Charts) (B7).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_STOCKVIEW_H
#define CASHFLOOD_VIEWS_STOCKVIEW_H

#include <QWidget>

class AppContext;
class QLabel;
class QLineEdit;
class QListWidget;
class QTableView;
class QuoteTableModel;

namespace QtCharts {
class QChart;
class QChartView;
} // namespace QtCharts

class StockView : public QWidget
{
    Q_OBJECT

public:
    explicit StockView(AppContext &context, QWidget *parent = nullptr);

private slots:
    void onAddSymbol();
    void onRemoveSymbol();
    void onRefreshSelected();
    void onQuotesUpdated(const QString &symbol);
    void onRefreshFailed(const QString &symbol, const QString &message);

private:
    void reloadSymbolsList();
    void displaySymbolQuotes(const QString &symbol);

    AppContext &m_context;
    QLineEdit *m_symbolEdit = nullptr;
    QListWidget *m_symbolsList = nullptr;
    QLabel *m_statusLabel = nullptr;
    QuoteTableModel *m_quoteModel = nullptr;
    QTableView *m_table = nullptr;
    QtCharts::QChart *m_chart = nullptr;
    QtCharts::QChartView *m_chartView = nullptr;
};

#endif // CASHFLOOD_VIEWS_STOCKVIEW_H
