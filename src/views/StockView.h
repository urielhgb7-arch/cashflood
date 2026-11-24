/**
 * @file StockView.h
 * @brief Vue boursière complète : devises, catalogue marché glisser-déposer, BRVM, bougies/courbe et 8 horizons (B7).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_STOCKVIEW_H
#define CASHFLOOD_VIEWS_STOCKVIEW_H

#include "models/StockQuote.h"

#include <QWidget>

class AppContext;
class QButtonGroup;
class QComboBox;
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

/**
 * @brief Permet de parcourir les produits du marché (BRVM, US, Europe, Crypto/Indices),
 *        de les glisser-déposer dans les valeurs suivies, de choisir la devise d'affichage
 *        (XOF, EUR, USD, GBP), le style (Courbe ou Bougies) et l'horizon (1h à Max).
 */
class StockView : public QWidget
{
    Q_OBJECT

public:
    explicit StockView(AppContext &context, QWidget *parent = nullptr);

private slots:
    void onAddSymbol();
    void onRemoveSymbol();
    void onRefreshSelected();
    void onCatalogFilterChanged();
    void onQuotesUpdated(const QString &symbol, StockTimeframe timeframe);
    void onRefreshFailed(const QString &symbol, StockTimeframe timeframe, const QString &message);

private:
    void followAndSelectSymbol(const QString &symbol);
    void reloadSymbolsList();
    void populateMarketCatalog();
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
    QLineEdit *m_catalogSearch = nullptr;
    QComboBox *m_marketFilterCombo = nullptr;
    QListWidget *m_catalogList = nullptr;

    QLabel *m_symbolHeaderLabel = nullptr;
    QLabel *m_priceLabel = nullptr;
    QLabel *m_changePill = nullptr;
    QLabel *m_statusLabel = nullptr;
    QComboBox *m_currencyCombo = nullptr;
    QButtonGroup *m_styleGroup = nullptr;
    QButtonGroup *m_timeframeGroup = nullptr;
    QPushButton *m_toggleTableBtn = nullptr;
    QuoteTableModel *m_quoteModel = nullptr;
    QTableView *m_table = nullptr;
    QtCharts::QChart *m_chart = nullptr;
    QtCharts::QChartView *m_chartView = nullptr;
};

#endif // CASHFLOOD_VIEWS_STOCKVIEW_H
