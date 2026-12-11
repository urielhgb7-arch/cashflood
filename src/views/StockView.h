/**
 * @file StockView.h
 * @brief Vue boursière complète : devises, catalogue marché glisser-déposer, BRVM, bougies/courbe et 8 horizons (B7).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_STOCKVIEW_H
#define CASHFLOOD_VIEWS_STOCKVIEW_H

#include "models/StockQuote.h"
#include "views/BrokerTickerWidget.h"
#include "views/ChartSkeletonWidget.h"

#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QCandlestickSeries>
#include <QtCharts/QCategoryAxis>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QHideEvent>
#include <QMap>
#include <QStackedWidget>
#include <QWidget>

class AppContext;
class QButtonGroup;
class QComboBox;
class QDoubleSpinBox;
class QFrame;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QScrollArea;
class QShowEvent;
class QTableView;
class QTimer;
class QuoteTableModel;

/**
 * @brief Affiche les cours boursiers (BRVM, US, Europe, Crypto) avec actualisation automatique,
 *        catalogue glisser-deposer, conversion de devises et modes Courbe ou Bougies.
 */
class StockView : public QWidget
{
    Q_OBJECT

public:
    explicit StockView(AppContext &context, QWidget *parent = nullptr);

public slots:
    void focusSymbol(const QString &symbol);

signals:
    void openSimulatorRequested();

protected:
    void showEvent(QShowEvent *event) override;
    /** @brief Met en pause le ruban défilant lorsque la vue bourse est masquée. */
    void hideEvent(QHideEvent *event) override;

private slots:
    void onAddSymbol();
    void onRemoveSymbol();
    void onRefreshSelected();
    void onLiveTick();
    void onCatalogFilterChanged();
    void onQuotesUpdated(const QString &symbol, StockTimeframe timeframe);
    void onRefreshFailed(const QString &symbol, StockTimeframe timeframe, const QString &message);

private:
    void followAndSelectSymbol(const QString &symbol);
    void reloadSymbolsList();
    void populateMarketCatalog();
    /** @brief Précharge les cotations de tous les actifs affichés dans le ruban broker. */
    void preloadWatchedQuotes();
    /** @brief Met à jour les prix et variations du bandeau boursier continu. */
    void refreshTickerItems();
    /** @brief Renvoie la liste unifiée des symboles affichés dans le ruban défilant. */
    QStringList tickerSymbols() const;
    void displaySymbolQuotes(const QString &symbol);
    void updateQuoteHeader(const QString &symbol, const QList<StockQuote> &list);
    void updateCryptoConverter(double currentUnitPrice);
    void checkPriceAlert(const QString &symbol, double currentPrice);
    void renderLineChart(const QList<StockQuote> &list, bool dark, bool canPatch);
    void renderCandlestickChart(const QList<StockQuote> &list, bool dark, bool canPatch);
    /** @brief Construit ou met à jour l'axe des divisions temporelles sans troncature "...". */
    void populateDivisionAxis(QtCharts::QCategoryAxis *axisX,
                              const QList<StockQuote> &points,
                              double minX,
                              double maxX,
                              const QColor &labelCol,
                              const QColor &gridCol) const;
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
    QStackedWidget *m_catalogStack = nullptr;
    QScrollArea *m_catalogScroll = nullptr;
    QWidget *m_catalogGroupsContainer = nullptr;
    bool m_catalogGroupedMode = true;

    QLabel *m_symbolHeaderLabel = nullptr;
    QLabel *m_priceLabel = nullptr;
    QLabel *m_pairEquivLabel = nullptr;
    QLabel *m_changePill = nullptr;
    QLabel *m_statusLabel = nullptr;
    QFrame *m_cryptoConvCard = nullptr;
    QDoubleSpinBox *m_convXofSpin = nullptr;
    QLabel *m_convResultLabel = nullptr;
    QDoubleSpinBox *m_alertThresholdSpin = nullptr;
    QMap<QString, double> m_priceAlerts;
    double m_lastDisplayedPrice = 0.0;
    QButtonGroup *m_marketModeGroup = nullptr;
    QComboBox *m_currencyCombo = nullptr;
    QButtonGroup *m_styleGroup = nullptr;
    QButtonGroup *m_timeframeGroup = nullptr;
    QPushButton *m_liveBtn = nullptr;
    QPushButton *m_toggleTableBtn = nullptr;
    BrokerTickerWidget *m_ticker = nullptr;
    QuoteTableModel *m_quoteModel = nullptr;
    QFrame *m_historyCard = nullptr;
    QTableView *m_table = nullptr;
    QtCharts::QChart *m_chart = nullptr;
    QtCharts::QChartView *m_chartView = nullptr;
    ChartSkeletonWidget *m_skeletonWidget = nullptr;
    QStackedWidget *m_chartStack = nullptr;
    QTimer *m_liveTimer = nullptr;
    int m_liveTickCount = 0;
    int m_tickerCursor = 0;
    QString m_lastRenderedSymbol;

    QString m_chartSymbol;
    StockTimeframe m_chartTimeframe = StockTimeframe::Days30;
    StockChartStyle m_chartStyleState = StockChartStyle::Candlestick;
    bool m_chartDark = false;
    QtCharts::QLineSeries *m_activeLineSeries = nullptr;
    QtCharts::QCandlestickSeries *m_activeCandleSeries = nullptr;
    QtCharts::QBarCategoryAxis *m_activeBarAxis = nullptr;
    QtCharts::QCategoryAxis *m_activeAxisX = nullptr;
    QtCharts::QValueAxis *m_activeAxisY = nullptr;
    QList<StockQuote> m_displayedQuotes;
};

#endif // CASHFLOOD_VIEWS_STOCKVIEW_H
