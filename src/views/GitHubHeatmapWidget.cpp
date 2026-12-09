/**
 * @file GitHubHeatmapWidget.cpp
 * @brief Implémentation exacte de la heatmap GitHub (53 semaines x 7 jours, 5 niveaux de vert).
 * @author Groupe 08
 */

#include "views/GitHubHeatmapWidget.h"

#include "utils/AppInfo.h"

#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QToolTip>

namespace {

// Palette bicolore : Rouge (-4..-1) pour depenses nettes, Neutre (0), Vert (+1..+4) pour gains nets
QColor cashflowLevelColor(int level, bool dark)
{
    if (!dark) {
        switch (level) {
        case -4: return QColor(QStringLiteral("#991B1B"));
        case -3: return QColor(QStringLiteral("#DC2626"));
        case -2: return QColor(QStringLiteral("#F87171"));
        case -1: return QColor(QStringLiteral("#FECACA"));
        case 0:  return QColor(QStringLiteral("#EBEDF0"));
        case 1:  return QColor(QStringLiteral("#9BE9A8"));
        case 2:  return QColor(QStringLiteral("#40C463"));
        case 3:  return QColor(QStringLiteral("#30A14E"));
        default: return QColor(QStringLiteral("#216E39"));
        }
    }
    switch (level) {
    case -4: return QColor(QStringLiteral("#F87171"));
    case -3: return QColor(QStringLiteral("#DC2626"));
    case -2: return QColor(QStringLiteral("#991B1B"));
    case -1: return QColor(QStringLiteral("#5C1C1C"));
    case 0:  return QColor(QStringLiteral("#161B22"));
    case 1:  return QColor(QStringLiteral("#0E4429"));
    case 2:  return QColor(QStringLiteral("#006D32"));
    case 3:  return QColor(QStringLiteral("#26A641"));
    default: return QColor(QStringLiteral("#39D353"));
    }
}

int scaleBucket(qint64 val, qint64 maxVal)
{
    if (val <= 0 || maxVal <= 0) {
        return 1;
    }
    const double ratio = static_cast<double>(val) / static_cast<double>(maxVal);
    if (ratio <= 0.25) {
        return 1;
    }
    if (ratio <= 0.50) {
        return 2;
    }
    if (ratio <= 0.75) {
        return 3;
    }
    return 4;
}

} // namespace

GitHubHeatmapWidget::GitHubHeatmapWidget(QWidget *parent)
    : QWidget(parent)
    , m_year(QDate::currentDate().year())
{
    setMouseTracking(true);
    setMinimumHeight(182);

    auto *topRow = new QHBoxLayout();
    topRow->setContentsMargins(0, 0, 0, 0);
    topRow->setSpacing(6);

    m_summaryLabel = new QLabel(this);
    m_summaryLabel->setProperty("sectionTitle", true);

    m_prevYearBtn = new QPushButton(QStringLiteral("<"), this);
    m_prevYearBtn->setFixedSize(26, 26);
    m_prevYearBtn->setCursor(Qt::PointingHandCursor);

    m_yearLabel = new QLabel(QString::number(m_year), this);
    m_yearLabel->setProperty("mono", true);
    m_yearLabel->setAlignment(Qt::AlignCenter);
    m_yearLabel->setFixedWidth(44);

    m_nextYearBtn = new QPushButton(QStringLiteral(">"), this);
    m_nextYearBtn->setFixedSize(26, 26);
    m_nextYearBtn->setCursor(Qt::PointingHandCursor);

    topRow->addWidget(m_summaryLabel, 1);
    topRow->addWidget(m_prevYearBtn);
    topRow->addWidget(m_yearLabel);
    topRow->addWidget(m_nextYearBtn);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 8, 10, 8);
    mainLayout->addLayout(topRow);
    mainLayout->addStretch(1);

    connect(m_prevYearBtn, &QPushButton::clicked, this, [this]() {
        --m_year;
        m_yearLabel->setText(QString::number(m_year));
        emit yearChanged(m_year);
    });
    connect(m_nextYearBtn, &QPushButton::clicked, this, [this]() {
        ++m_year;
        m_yearLabel->setText(QString::number(m_year));
        emit yearChanged(m_year);
    });
}

void GitHubHeatmapWidget::setYearData(int year, const QMap<QDate, qint64> &dailyAmounts)
{
    QMap<QDate, DailyCashFlow> converted;
    for (auto it = dailyAmounts.constBegin(); it != dailyAmounts.constEnd(); ++it) {
        if (it.value() > 0) {
            converted[it.key()].expenses = it.value();
        }
    }
    setYearCashFlow(year, converted);
}

void GitHubHeatmapWidget::setYearCashFlow(int year, const QMap<QDate, DailyCashFlow> &dailyFlows)
{
    m_year = year;
    m_yearLabel->setText(QString::number(m_year));
    m_flows = dailyFlows;
    m_maxGain = 0;
    m_maxExpense = 0;
    m_yearIncome = 0;
    m_yearExpenses = 0;
    m_activeDays = 0;

    for (auto it = m_flows.constBegin(); it != m_flows.constEnd(); ++it) {
        if (it.key().year() != m_year) {
            continue;
        }
        const qint64 inc = qMax<qint64>(0, it.value().income);
        const qint64 exp = qMax<qint64>(0, it.value().expenses);
        if (inc > 0 || exp > 0) {
            ++m_activeDays;
            m_yearIncome += inc;
            m_yearExpenses += exp;
            if (inc >= exp && (inc - exp) > m_maxGain) {
                m_maxGain = inc - exp;
            }
            if (exp > inc && (exp - inc) > m_maxExpense) {
                m_maxExpense = exp - inc;
            }
        }
    }

    const QString incTxt = m_privacy ? QStringLiteral("•••• XOF") : AppInfo::formatAmount(m_yearIncome);
    const QString expTxt = m_privacy ? QStringLiteral("•••• XOF") : AppInfo::formatAmount(m_yearExpenses);
    m_summaryLabel->setText(
        QStringLiteral("Activité %1 (%2 j.) : +%3 gagnés  |  -%4 dépensés")
            .arg(m_year)
            .arg(m_activeDays)
            .arg(incTxt, expTxt));

    rebuildGridCells();
    update();
}

void GitHubHeatmapWidget::setThemeMode(ThemeMode mode)
{
    m_theme = mode;
    update();
}

void GitHubHeatmapWidget::setPrivacyMode(bool enabled)
{
    m_privacy = enabled;
    setYearCashFlow(m_year, m_flows);
}

int GitHubHeatmapWidget::selectedYear() const
{
    return m_year;
}

QSize GitHubHeatmapWidget::minimumSizeHint() const
{
    return QSize(680, 182);
}

void GitHubHeatmapWidget::rebuildGridCells()
{
    m_cells.clear();
    const QDate jan1(m_year, 1, 1);
    const QDate dec31(m_year, 12, 31);
    // Sur GitHub, les colonnes commencent le dimanche (row 0 = Dim .. row 6 = Sam)
    const int jan1Dow = jan1.dayOfWeek() % 7;
    const QDate gridStart = jan1.addDays(-jan1Dow);

    const int totalDays = gridStart.daysTo(dec31) + 1;
    m_cells.reserve(totalDays);

    for (int i = 0; i < totalDays; ++i) {
        const QDate d = gridStart.addDays(i);
        CellInfo ci;
        ci.date = d;
        if (d.year() == m_year) {
            const DailyCashFlow flow = m_flows.value(d);
            ci.income = qMax<qint64>(0, flow.income);
            ci.expenses = qMax<qint64>(0, flow.expenses);
            if (ci.expenses > ci.income) {
                ci.level = -scaleBucket(ci.expenses - ci.income, m_maxExpense);
            } else if (ci.income > 0) {
                ci.level = scaleBucket(ci.income - ci.expenses, m_maxGain);
            }
        }
        m_cells.append(ci);
    }
}

int GitHubHeatmapWidget::hitCell(const QPoint &pos) const
{
    for (int i = 0; i < m_cells.size(); ++i) {
        if (m_cells.at(i).rect.contains(pos)) {
            return i;
        }
    }
    return -1;
}

void GitHubHeatmapWidget::mouseMoveEvent(QMouseEvent *event)
{
    const int idx = hitCell(event->pos());
    if (idx != m_hoveredIdx) {
        m_hoveredIdx = idx;
        update();
    }
    if (idx >= 0 && m_cells.at(idx).date.year() == m_year) {
        const CellInfo &c = m_cells.at(idx);
        const QLocale fr(QLocale::French);
        const QString dateTxt = fr.toString(c.date, QStringLiteral("dddd d MMMM yyyy"));
        QString msg;
        if (c.income > 0 || c.expenses > 0) {
            const qint64 netDay = c.income - c.expenses;
            const QString incStr = m_privacy ? QStringLiteral("••••") : AppInfo::formatAmount(c.income);
            const QString expStr = m_privacy ? QStringLiteral("••••") : AppInfo::formatAmount(c.expenses);
            const QString netStr = m_privacy ? QStringLiteral("••••")
                                             : QStringLiteral("%1%2").arg(netDay >= 0 ? QStringLiteral("+") : QString(), AppInfo::formatAmount(netDay));
            msg = QStringLiteral("%1\nGains : +%2 | Dépenses : -%3\nBilan du jour : %4")
                      .arg(dateTxt, incStr, expStr, netStr);
        } else {
            msg = QStringLiteral("Aucune opération le %1").arg(dateTxt);
        }
        QToolTip::showText(event->globalPos(), msg, this);
    } else {
        QToolTip::hideText();
    }
    QWidget::mouseMoveEvent(event);
}

void GitHubHeatmapWidget::leaveEvent(QEvent *event)
{
    m_hoveredIdx = -1;
    update();
    QWidget::leaveEvent(event);
}

void GitHubHeatmapWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        const int idx = hitCell(event->pos());
        if (idx >= 0 && m_cells.at(idx).date.year() == m_year) {
            emit dateClicked(m_cells.at(idx).date);
        }
    }
    QWidget::mousePressEvent(event);
}

void GitHubHeatmapWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    if (m_cells.isEmpty()) {
        rebuildGridCells();
    }

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const bool dark = (m_theme == ThemeMode::Dark);
    const QColor labelCol = dark ? QColor(QStringLiteral("#8B949E")) : QColor(QStringLiteral("#57606A"));
    const QColor cellStroke = dark ? QColor(255, 255, 255, 14) : QColor(27, 31, 35, 16);

    const qreal leftAxisW = 36.0;
    const qreal topHeaderH = 56.0;
    const qreal bottomLegendH = 26.0;

    const int cols = (m_cells.size() + 6) / 7;
    const qreal availW = qMax(100.0, width() - leftAxisW - 14.0);
    const qreal availH = qMax(40.0, height() - topHeaderH - bottomLegendH);

    const qreal stepX = availW / qMax(1, cols);
    const qreal stepY = availH / 7.0;
    const qreal cellSz = qBound(6.0, qMin(stepX, stepY) - 2.6, 14.0);
    const qreal gap = qBound(1.5, qMin(stepX, stepY) - cellSz, 4.0);
    const qreal pitch = cellSz + gap;

    const qreal originX = leftAxisW + qMax(0.0, (availW - cols * pitch) / 2.0);
    const qreal originY = topHeaderH;

    QFont axisFont(QStringLiteral("DM Sans"), 8);
    p.setFont(axisFont);
    p.setPen(labelCol);

    // Libelles Lun / Mer / Ven exacts sur les lignes 1, 3, 5 (Dim=0..Sam=6)
    const struct { int row; QString txt; } rowLabels[] = {
        {1, QStringLiteral("Lun")},
        {3, QStringLiteral("Mer")},
        {5, QStringLiteral("Ven")}
    };
    for (const auto &rl : rowLabels) {
        const QRectF r(4.0, originY + rl.row * pitch, leftAxisW - 8.0, cellSz);
        p.drawText(r, Qt::AlignLeft | Qt::AlignVCenter, rl.txt);
    }

    // Libelles des 12 mois en haut des colonnes
    const QStringList monthsShort = {
        QStringLiteral("Jan"), QStringLiteral("Fév"), QStringLiteral("Mar"), QStringLiteral("Avr"),
        QStringLiteral("Mai"), QStringLiteral("Juin"), QStringLiteral("Juil"), QStringLiteral("Août"),
        QStringLiteral("Sep"), QStringLiteral("Oct"), QStringLiteral("Nov"), QStringLiteral("Déc")
    };
    int lastMonth = -1;
    qreal lastMonthX = -50.0;

    for (int i = 0; i < m_cells.size(); ++i) {
        CellInfo &ci = m_cells[i];
        const int col = i / 7;
        const int row = i % 7;
        const qreal x = originX + col * pitch;
        const qreal y = originY + row * pitch;
        ci.rect = QRectF(x, y, cellSz, cellSz);

        if (row == 0 && ci.date.year() == m_year) {
            const int m = ci.date.month();
            if (m != lastMonth && x - lastMonthX >= 26.0) {
                p.setPen(labelCol);
                p.drawText(QRectF(x, originY - 17.0, 34.0, 14.0), Qt::AlignLeft | Qt::AlignVCenter, monthsShort.at(m - 1));
                lastMonth = m;
                lastMonthX = x;
            }
        }

        if (ci.date.year() != m_year) {
            ci.rect = QRectF();
            continue;
        }

        const QColor fill = cashflowLevelColor(ci.level, dark);
        p.setBrush(fill);
        if (i == m_hoveredIdx) {
            p.setPen(QPen(dark ? QColor(QStringLiteral("#E2FA3A")) : QColor(QStringLiteral("#11130C")), 1.4));
        } else {
            p.setPen(QPen(cellStroke, 1.0));
        }
        p.drawRoundedRect(ci.rect, 2.2, 2.2);
    }

    // Legende bicolore : Dépenses [-4..-1] Neutre [0] [+1..+4] Gains
    const qreal legY = originY + 7 * pitch + 7.0;
    const int levels[] = {-4, -3, -2, -1, 0, 1, 2, 3, 4};
    const qreal blocksW = 9 * (cellSz + 3.0);
    qreal legX = originX + cols * pitch - (blocksW + 106.0);
    p.setPen(labelCol);
    p.drawText(QRectF(legX, legY, 56.0, cellSz), Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("Dépenses"));
    legX += 60.0;
    for (int lvl : levels) {
        p.setBrush(cashflowLevelColor(lvl, dark));
        p.setPen(QPen(cellStroke, 1.0));
        p.drawRoundedRect(QRectF(legX, legY, cellSz, cellSz), 2.2, 2.2);
        legX += cellSz + 3.0;
    }
    p.setPen(labelCol);
    p.drawText(QRectF(legX + 2.0, legY, 44.0, cellSz), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Gains"));
}
