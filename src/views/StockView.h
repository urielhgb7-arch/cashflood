/**
 * @file StockView.h
 * @brief Vue boursière épurée : look modifiable (Courbe / Bougies OHLC) et 8 horizons (1h à Max) (B7).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_STOCKVIEW_H
#define CASHFLOOD_VIEWS_STOCKVIEW_H

#include "models/StockQuote.h"

#include <QWidget>

class AppContext;
class QButtonGroup;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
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
    void onQuotesUpdated(const QString &symbol, StockTimeframe timeframe);
    void onRefreshFailed(const QString &symbol, StockTimeframe timeframe, const QString &message);

private:
    void reloadSymbolsList();
    void displaySymbolQuotes(const QString &symbol);
    void updateQuoteHeader(const QString &symbol, const QList<StockQuote> &list);
    void renderLineChart(const QList<StockQuote> &list, bool dark);
    void renderCandlestickChart(const QList<StockQuote> &list, bool dark);
    QString formatAxisLabel(const StockQuote &q) const;
    QString currentSymbol() const;

    AppContext &m_context;
    StockTimeframe m_timeframe = StockTimeframe::Days30;
    StockChartStyle m_chartStyle = StockChartStyle::Candlestick;

    QLineEdit *m_symbolEdit = nullptr;
    QListWidget *m_symbolsList = nullptr;
    QLabel *m_symbolHeaderLabel = nullptr;
    QLabel *m_priceLabel = nullptr;
    QLabel *m_changePill = nullptr;
    QLabel *m_statusLabel = nullptr;
    QButtonGroup *m_styleGroup = nullptr;
    QButtonGroup *m_timeframeGroup = nullptr;
    QPushButton *m_toggleTableBtn = nullptr;
    QuoteTableModel *m_quoteModel = nullptr;
    QTableView *m_table = nullptr;
    QtCharts::QChart *m_chart = nullptr;
    QtCharts::QChartView *m_chartView = nullptr;
};

#endif // CASHFLOOD_VIEWS_STOCKVIEW_H
