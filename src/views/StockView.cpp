/**
 * @file StockView.cpp
 * @brief Implémentation soignée de la vue boursière avec courbe adaptative clair/sombre (B7).
 * @author Groupe 08
 */

#include "views/StockView.h"

#include "qtmodels/QuoteTableModel.h"
#include "services/AppContext.h"
#include "services/SettingsService.h"
#include "services/StockService.h"

#include <QtCharts/QCategoryAxis>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QBrush>
#include <QColor>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QPen>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>
#include <QVariant>

StockView::StockView(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(14);

    auto *title = new QLabel(QStringLiteral("Suivi boursier"), this);
    title->setProperty("pageTitle", true);
    auto *subtitle = new QLabel(QStringLiteral("Cotations réelles Yahoo Finance sur 3 mois avec repli automatique hors ligne."), this);
    subtitle->setProperty("pageSubtitle", true);

    auto *toolbarCard = new QFrame(this);
    toolbarCard->setProperty("card", true);
    auto *toolbar = new QHBoxLayout(toolbarCard);
    toolbar->setContentsMargins(14, 10, 14, 10);
    toolbar->setSpacing(8);

    m_symbolEdit = new QLineEdit(toolbarCard);
    m_symbolEdit->setPlaceholderText(QStringLiteral("Symbole Yahoo Finance (AAPL, MSFT, TSLA, MC.PA, BTC-USD)..."));
    auto *addBtn = new QPushButton(QStringLiteral("Suivre"), toolbarCard);
    addBtn->setProperty("primary", true);
    addBtn->setCursor(Qt::PointingHandCursor);
    auto *removeBtn = new QPushButton(QStringLiteral("Retirer"), toolbarCard);
    removeBtn->setProperty("danger", true);
    removeBtn->setCursor(Qt::PointingHandCursor);
    auto *refreshBtn = new QPushButton(QStringLiteral("Actualiser"), toolbarCard);
    refreshBtn->setCursor(Qt::PointingHandCursor);

    toolbar->addWidget(m_symbolEdit, 1);
    toolbar->addWidget(addBtn);
    toolbar->addWidget(removeBtn);
    toolbar->addWidget(refreshBtn);

    m_statusLabel = new QLabel(QStringLiteral("Sélectionnez une valeur puis cliquez sur Actualiser."), this);
    m_statusLabel->setProperty("muted", true);

    auto *body = new QHBoxLayout();
    body->setSpacing(14);
    m_symbolsList = new QListWidget(this);
    m_symbolsList->setFixedWidth(165);

    auto *rightPane = new QVBoxLayout();
    rightPane->setSpacing(14);

    auto *chartCard = new QFrame(this);
    chartCard->setProperty("card", true);
    auto *chartCardLay = new QVBoxLayout(chartCard);
    chartCardLay->setContentsMargins(10, 10, 10, 10);

    m_chart = new QtCharts::QChart();
    m_chart->legend()->hide();
    m_chart->setBackgroundVisible(false);
    QFont titleFont;
    titleFont.setPointSize(11);
    titleFont.setBold(true);
    m_chart->setTitleFont(titleFont);
    m_chartView = new QtCharts::QChartView(m_chart, chartCard);
    m_chartView->setRenderHint(QPainter::Antialiasing, true);
    m_chartView->setStyleSheet(QStringLiteral("background: transparent; border: none;"));
    chartCardLay->addWidget(m_chartView);

    m_quoteModel = new QuoteTableModel(this);
    m_table = new QTableView(this);
    m_table->setModel(m_quoteModel);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(34);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    rightPane->addWidget(chartCard, 2);
    rightPane->addWidget(m_table, 1);

    body->addWidget(m_symbolsList);
    body->addLayout(rightPane, 1);

    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addWidget(toolbarCard);
    layout->addWidget(m_statusLabel);
    layout->addLayout(body, 1);

    connect(addBtn, &QPushButton::clicked, this, &StockView::onAddSymbol);
    connect(m_symbolEdit, &QLineEdit::returnPressed, this, &StockView::onAddSymbol);
    connect(removeBtn, &QPushButton::clicked, this, &StockView::onRemoveSymbol);
    connect(refreshBtn, &QPushButton::clicked, this, &StockView::onRefreshSelected);
    connect(m_symbolsList, &QListWidget::currentTextChanged, this, [this](const QString &sym) {
        if (!sym.isEmpty()) {
            displaySymbolQuotes(sym);
            if (m_context.stocks().quotes(sym).isEmpty()) {
                m_context.stocks().refresh(sym);
            }
        }
    });
    connect(&m_context.stocks(), &StockService::quotesUpdated, this, &StockView::onQuotesUpdated);
    connect(&m_context.stocks(), &StockService::refreshFailed, this, &StockView::onRefreshFailed);
    connect(&m_context.settings(), &SettingsService::themeModeChanged, this, [this]() {
        if (const QListWidgetItem *item = m_symbolsList->currentItem()) {
            displaySymbolQuotes(item->text());
        }
    });

    reloadSymbolsList();
}

void StockView::onAddSymbol()
{
    const QString sym = m_symbolEdit->text().trimmed().toUpper();
    if (sym.isEmpty()) {
        return;
    }
    if (m_context.stocks().addSymbol(sym)) {
        m_symbolEdit->clear();
        reloadSymbolsList();
        m_context.stocks().refresh(sym);
    }
}

void StockView::onRemoveSymbol()
{
    const QListWidgetItem *item = m_symbolsList->currentItem();
    if (item == nullptr) {
        return;
    }
    if (m_context.stocks().removeSymbol(item->text())) {
        reloadSymbolsList();
    }
}

void StockView::onRefreshSelected()
{
    const QListWidgetItem *item = m_symbolsList->currentItem();
    if (item == nullptr) {
        return;
    }
    m_statusLabel->setText(QStringLiteral("Actualisation en direct de %1...").arg(item->text()));
    m_context.stocks().refresh(item->text());
}

void StockView::onQuotesUpdated(const QString &symbol)
{
    const QListWidgetItem *item = m_symbolsList->currentItem();
    if (item != nullptr && item->text().compare(symbol, Qt::CaseInsensitive) == 0) {
        displaySymbolQuotes(symbol);
        const QList<StockQuote> list = m_context.stocks().quotes(symbol);
        if (!list.isEmpty()) {
            m_statusLabel->setText(
                QStringLiteral("%1 — Dernier cours : %2 (%3) · %4 séances chargées")
                    .arg(symbol)
                    .arg(QString::number(list.last().close, 'f', 2))
                    .arg(list.last().date.toString(QStringLiteral("dd/MM/yyyy")))
                    .arg(list.size()));
        }
    }
}

void StockView::onRefreshFailed(const QString &symbol, const QString &message)
{
    m_statusLabel->setText(QStringLiteral("Mode hors ligne (%1) : %2").arg(symbol, message));
}

void StockView::reloadSymbolsList()
{
    m_symbolsList->blockSignals(true);
    m_symbolsList->clear();
    m_symbolsList->addItems(m_context.stocks().watchedSymbols());
    m_symbolsList->blockSignals(false);
    if (m_symbolsList->count() > 0) {
        m_symbolsList->setCurrentRow(0);
    }
}

void StockView::displaySymbolQuotes(const QString &symbol)
{
    const QList<StockQuote> list = m_context.stocks().quotes(symbol);
    m_quoteModel->setQuotes(list);

    const bool dark = (m_context.settings().themeMode() == ThemeMode::Dark);
    const QColor titleCol = dark ? QColor(QStringLiteral("#E2E8F0")) : QColor(QStringLiteral("#18181B"));
    const QColor labelCol = dark ? QColor(QStringLiteral("#94A3B8")) : QColor(QStringLiteral("#71717A"));
    const QColor gridCol = dark ? QColor(QStringLiteral("#1F2937")) : QColor(QStringLiteral("#E4E4E7"));
    const QColor lineCol = dark ? QColor(QStringLiteral("#38BDF8")) : QColor(QStringLiteral("#0284C7"));

    m_chart->removeAllSeries();
    for (QtCharts::QAbstractAxis *axis : m_chart->axes()) {
        m_chart->removeAxis(axis);
    }
    m_chart->setTitle(QStringLiteral("Cours de clôture — %1").arg(symbol));
    m_chart->setTitleBrush(QBrush(titleCol));

    if (list.isEmpty()) {
        return;
    }

    auto *series = new QtCharts::QLineSeries(m_chart);
    series->setPen(QPen(lineCol, 2.5));
    auto *axisX = new QtCharts::QCategoryAxis(m_chart);
    auto *axisY = new QtCharts::QValueAxis(m_chart);

    double minClose = list.first().close;
    double maxClose = list.first().close;
    const int labelStep = qMax(1, list.size() / 6);

    for (int i = 0; i < list.size(); ++i) {
        const StockQuote &q = list.at(i);
        series->append(i, q.close);
        if (i % labelStep == 0 || i == list.size() - 1) {
            axisX->append(q.date.toString(QStringLiteral("dd/MM")), i);
        }
        if (q.close < minClose) {
            minClose = q.close;
        }
        if (q.close > maxClose) {
            maxClose = q.close;
        }
    }

    const double pad = (maxClose == minClose) ? 5.0 : ((maxClose - minClose) * 0.1);
    axisX->setRange(0, list.size() > 1 ? (list.size() - 1) : 1);
    axisY->setRange(minClose - pad, maxClose + pad);
    axisX->setLabelsColor(labelCol);
    axisX->setGridLineColor(gridCol);
    axisX->setLinePenColor(gridCol);
    axisY->setLabelsColor(labelCol);
    axisY->setGridLineColor(gridCol);
    axisY->setLinePenColor(gridCol);

    m_chart->addSeries(series);
    m_chart->addAxis(axisX, Qt::AlignBottom);
    m_chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisX);
    series->attachAxis(axisY);
}
