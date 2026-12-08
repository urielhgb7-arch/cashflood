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

// Palette GitHub authentique (Mode Clair & Mode Sombre)
QColor githubLevelColor(int level, bool dark)
{
    if (!dark) {
        switch (level) {
        case 0: return QColor(QStringLiteral("#EBEDF0"));
        case 1: return QColor(QStringLiteral("#9BE9A8"));
        case 2: return QColor(QStringLiteral("#40C463"));
        case 3: return QColor(QStringLiteral("#30A14E"));
        default: return QColor(QStringLiteral("#216E39"));
        }
    }
    switch (level) {
    case 0: return QColor(QStringLiteral("#161B22"));
    case 1: return QColor(QStringLiteral("#0E4429"));
    case 2: return QColor(QStringLiteral("#006D32"));
    case 3: return QColor(QStringLiteral("#26A641"));
    default: return QColor(QStringLiteral("#39D353"));
    }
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
    m_year = year;
    m_yearLabel->setText(QString::number(m_year));
    m_amounts = dailyAmounts;
    m_maxDaily = 0;
    m_yearTotal = 0;
    m_activeDays = 0;

    for (auto it = m_amounts.constBegin(); it != m_amounts.constEnd(); ++it) {
        if (it.key().year() == m_year && it.value() > 0) {
            m_yearTotal += it.value();
            ++m_activeDays;
            if (it.value() > m_maxDaily) {
                m_maxDaily = it.value();
            }
        }
    }

    const QString totalTxt = m_privacy ? QStringLiteral("•••••• XOF") : AppInfo::formatAmount(m_yearTotal);
    m_summaryLabel->setText(
        QStringLiteral("%1 de dépenses sur %2 jours actifs en %3")
            .arg(totalTxt)
            .arg(m_activeDays)
            .arg(m_year));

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
    setYearData(m_year, m_amounts);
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
            ci.amount = m_amounts.value(d, 0);
            if (ci.amount > 0 && m_maxDaily > 0) {
                const double ratio = static_cast<double>(ci.amount) / static_cast<double>(m_maxDaily);
                if (ratio <= 0.25) {
                    ci.level = 1;
                } else if (ratio <= 0.50) {
                    ci.level = 2;
                } else if (ratio <= 0.75) {
                    ci.level = 3;
                } else {
                    ci.level = 4;
                }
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
        const QString msg = (c.amount > 0)
                                ? QStringLiteral("%1 dépensés le %2")
                                      .arg(m_privacy ? QStringLiteral("•••• XOF") : AppInfo::formatAmount(c.amount), dateTxt)
                                : QStringLiteral("Aucune dépense le %1").arg(dateTxt);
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

        const QColor fill = githubLevelColor(ci.level, dark);
        p.setBrush(fill);
        if (i == m_hoveredIdx) {
            p.setPen(QPen(dark ? QColor(QStringLiteral("#E2FA3A")) : QColor(QStringLiteral("#11130C")), 1.4));
        } else {
            p.setPen(QPen(cellStroke, 1.0));
        }
        p.drawRoundedRect(ci.rect, 2.2, 2.2);
    }

    // Legende GitHub "Moins [][][][][] Plus" en bas a droite
    const qreal legY = originY + 7 * pitch + 7.0;
    qreal legX = originX + cols * pitch - (5 * (cellSz + 3.0) + 74.0);
    p.setPen(labelCol);
    p.drawText(QRectF(legX, legY, 34.0, cellSz), Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("Moins"));
    legX += 38.0;
    for (int lvl = 0; lvl <= 4; ++lvl) {
        p.setBrush(githubLevelColor(lvl, dark));
        p.setPen(QPen(cellStroke, 1.0));
        p.drawRoundedRect(QRectF(legX, legY, cellSz, cellSz), 2.2, 2.2);
        legX += cellSz + 3.0;
    }
    p.setPen(labelCol);
    p.drawText(QRectF(legX + 2.0, legY, 32.0, cellSz), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Plus"));
}
