/**
 * @file StockView.cpp
 * @brief Implémentation de la vue des valeurs boursières avec courbe et repli hors ligne (B7).
 * @author Groupe 08
 */

#include "views/StockView.h"

#include "qtmodels/QuoteTableModel.h"
#include "services/AppContext.h"
#include "services/StockService.h"

#include <QtCharts/QCategoryAxis>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>

StockView::StockView(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);

    auto *toolbar = new QHBoxLayout();
    m_symbolEdit = new QLineEdit(this);
    m_symbolEdit->setPlaceholderText(QStringLiteral("Symbole (ex. AAPL, MSFT, GOOG)..."));
    auto *addBtn = new QPushButton(QStringLiteral("Suivre"), this);
    addBtn->setProperty("primary", true);
    auto *removeBtn = new QPushButton(QStringLiteral("Retirer"), this);
    removeBtn->setProperty("danger", true);
    auto *refreshBtn = new QPushButton(QStringLiteral("Actualiser"), this);

    toolbar->addWidget(m_symbolEdit);
    toolbar->addWidget(addBtn);
    toolbar->addWidget(removeBtn);
    toolbar->addWidget(refreshBtn);
    toolbar->addStretch();

    m_statusLabel = new QLabel(QStringLiteral("Sélectionnez une valeur puis cliquez sur Actualiser."), this);
    m_statusLabel->setStyleSheet(QStringLiteral("color: #64748B;"));

    auto *body = new QHBoxLayout();
    m_symbolsList = new QListWidget(this);
    m_symbolsList->setMaximumWidth(160);

    auto *rightPane = new QVBoxLayout();
    m_chart = new QtCharts::QChart();
    m_chart->legend()->hide();
    m_chartView = new QtCharts::QChartView(m_chart, this);
    m_chartView->setRenderHint(QPainter::Antialiasing, true);

    m_quoteModel = new QuoteTableModel(this);
    m_table = new QTableView(this);
    m_table->setModel(m_quoteModel);
    m_table->setAlternatingRowColors(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    rightPane->addWidget(m_chartView, 2);
    rightPane->addWidget(m_table, 1);

    body->addWidget(m_symbolsList);
    body->addLayout(rightPane, 1);

    layout->addLayout(toolbar);
    layout->addWidget(m_statusLabel);
    layout->addLayout(body, 1);

    connect(addBtn, &QPushButton::clicked, this, &StockView::onAddSymbol);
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
    m_statusLabel->setText(QStringLiteral("Actualisation de %1...").arg(item->text()));
    m_context.stocks().refresh(item->text());
}

void StockView::onQuotesUpdated(const QString &symbol)
{
    const QListWidgetItem *item = m_symbolsList->currentItem();
    if (item != nullptr && item->text().compare(symbol, Qt::CaseInsensitive) == 0) {
        displaySymbolQuotes(symbol);
        m_statusLabel->setText(QStringLiteral("Cotations à jour pour %1.").arg(symbol));
    }
}

void StockView::onRefreshFailed(const QString &symbol, const QString &message)
{
    m_statusLabel->setText(QStringLiteral("Mode local (%1) : %2").arg(symbol, message));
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

    m_chart->removeAllSeries();
    for (QtCharts::QAbstractAxis *axis : m_chart->axes()) {
        m_chart->removeAxis(axis);
    }
    m_chart->setTitle(QStringLiteral("Cours de clôture — %1").arg(symbol));

    if (list.isEmpty()) {
        return;
    }

    auto *series = new QtCharts::QLineSeries(m_chart);
    auto *axisX = new QtCharts::QCategoryAxis(m_chart);
    auto *axisY = new QtCharts::QValueAxis(m_chart);

    double minClose = list.first().close;
    double maxClose = list.first().close;

    for (int i = 0; i < list.size(); ++i) {
        const StockQuote &q = list.at(i);
        series->append(i, q.close);
        axisX->append(q.date.toString(QStringLiteral("dd/MM")), i);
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

    m_chart->addSeries(series);
    m_chart->addAxis(axisX, Qt::AlignBottom);
    m_chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisX);
    series->attachAxis(axisY);
}
