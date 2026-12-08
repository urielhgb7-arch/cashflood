/**
 * @file SimulatorWindow.h
 * @brief Fenetre independante de simulation de trading, investissement et paiement.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_SIMULATORWINDOW_H
#define CASHFLOOD_VIEWS_SIMULATORWINDOW_H

#include <QDialog>
#include <QList>
#include <QMap>
#include <QString>

class AppContext;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QSpinBox;
class QTableWidget;
class QTimer;

namespace QtCharts {
class QChart;
class QChartView;
} // namespace QtCharts

/**
 * @brief Permet de tester des achats/ventes d'actions au cours reel (argent virtuel)
 *        et de calculer des mensualites de paiement ou rendements d'investissement.
 */
class SimulatorWindow : public QDialog
{
    Q_OBJECT

public:
    explicit SimulatorWindow(AppContext &context, QWidget *parent = nullptr);

private slots:
    void onBuyClicked();
    void onSellClicked();
    void onResetPortfolio();
    void onAssetChanged();
    void refreshLivePrices();
    void updateOrderPreview();
    void recalculateFinanceSimulation();

private:
    struct Position {
        QString symbol;
        double quantity = 0.0;
        double avgPrice = 0.0;
    };

    double currentUnitPriceInDisplayCurrency(const QString &symbol) const;
    void refreshPortfolioUi();

    AppContext &m_context;
    double m_initialCash = 1000000.0;
    double m_cash = 1000000.0;
    double m_realizedPnl = 0.0;
    QMap<QString, Position> m_positions;

    // Onglet Trading
    QLabel *m_cashLabel = nullptr;
    QLabel *m_holdingsLabel = nullptr;
    QLabel *m_totalLabel = nullptr;
    QLabel *m_pnlLabel = nullptr;

    QComboBox *m_assetCombo = nullptr;
    QLabel *m_unitPriceLabel = nullptr;
    QDoubleSpinBox *m_qtySpin = nullptr;
    QDoubleSpinBox *m_feePctSpin = nullptr;
    QLabel *m_orderPreviewLabel = nullptr;
    QTableWidget *m_positionsTable = nullptr;
    QTableWidget *m_historyTable = nullptr;
    QTimer *m_priceTimer = nullptr;

    // Onglet Paiement & Placement
    QSpinBox *m_purchaseAmountSpin = nullptr;
    QSpinBox *m_downPaymentSpin = nullptr;
    QDoubleSpinBox *m_creditRateSpin = nullptr;
    QSpinBox *m_creditMonthsSpin = nullptr;
    QLabel *m_creditResultLabel = nullptr;

    QSpinBox *m_investInitialSpin = nullptr;
    QSpinBox *m_investMonthlySpin = nullptr;
    QDoubleSpinBox *m_investRateSpin = nullptr;
    QSpinBox *m_investYearsSpin = nullptr;
    QLabel *m_investResultLabel = nullptr;
    QtCharts::QChart *m_investChart = nullptr;
    QtCharts::QChartView *m_investChartView = nullptr;
};

#endif // CASHFLOOD_VIEWS_SIMULATORWINDOW_H
