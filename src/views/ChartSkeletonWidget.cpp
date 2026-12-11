/**
 * @file ChartSkeletonWidget.cpp
 * @brief Implémentation du chargement squelette animé façon reconstruction boursière.
 * @author Groupe 08
 */

#include "views/ChartSkeletonWidget.h"

#include <QFont>
#include <QLinearGradient>
#include <QPainter>

namespace {

constexpr qreal kSkeletonHeights[] = {
    0.26, 0.34, 0.22, 0.42, 0.48, 0.31, 0.28, 0.38, 0.54, 0.45,
    0.36, 0.29, 0.44, 0.58, 0.50, 0.41, 0.49, 0.63, 0.55, 0.46,
    0.52, 0.68, 0.60, 0.49, 0.57, 0.72, 0.64, 0.76
};

} // namespace

ChartSkeletonWidget::ChartSkeletonWidget(QWidget *parent)
    : QWidget(parent)
{
    m_timer = new QTimer(this);
    m_timer->setInterval(30);
    connect(m_timer, &QTimer::timeout, this, [this]() {
        m_phase += 0.025;
        if (m_phase > 1.4) {
            m_phase = -0.4;
        }
        update();
    });
}

void ChartSkeletonWidget::setDarkMode(bool dark)
{
    m_dark = dark;
    update();
}

void ChartSkeletonWidget::setLoadingSymbol(const QString &symbol)
{
    m_symbol = symbol.trimmed().toUpper();
    update();
}

void ChartSkeletonWidget::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    m_phase = -0.3;
    if (m_timer != nullptr && !m_timer->isActive()) {
        m_timer->start();
    }
}

void ChartSkeletonWidget::hideEvent(QHideEvent *event)
{
    QWidget::hideEvent(event);
    if (m_timer != nullptr && m_timer->isActive()) {
        m_timer->stop();
    }
}

void ChartSkeletonWidget::drawAxesSkeleton(QPainter &p,
                                           const QRectF &plotRect,
                                           const QColor &baseCol,
                                           const QColor &gridCol) const
{
    p.setPen(QPen(gridCol, 1.0));
    for (int i = 0; i < 5; ++i) {
        const qreal y = plotRect.top() + (plotRect.height() * i) / 4.0;
        p.drawLine(QPointF(plotRect.left(), y), QPointF(plotRect.right(), y));
        p.setBrush(baseCol);
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(QRectF(10.0, y - 5.0, 52.0, 10.0), 4.0, 4.0);
        p.setPen(QPen(gridCol, 1.0));
    }

    p.setPen(Qt::NoPen);
    p.setBrush(baseCol);
    for (int i = 0; i < 6; ++i) {
        const qreal x = plotRect.left() + (plotRect.width() * i) / 5.0 - 20.0;
        p.drawRoundedRect(QRectF(qMax(plotRect.left(), x), plotRect.bottom() + 10.0, 42.0, 10.0), 4.0, 4.0);
    }
}

void ChartSkeletonWidget::drawCandleSkeleton(QPainter &p,
                                             const QRectF &plotRect,
                                             const QColor &baseCol,
                                             const QColor &hiCol) const
{
    const int count = static_cast<int>(sizeof(kSkeletonHeights) / sizeof(kSkeletonHeights[0]));
    const qreal step = plotRect.width() / count;
    const qreal bodyW = qMax(6.0, step * 0.54);

    QLinearGradient shimmer(plotRect.left(), 0.0, plotRect.right(), 0.0);
    shimmer.setColorAt(qBound(0.0, m_phase - 0.18, 1.0), baseCol);
    shimmer.setColorAt(qBound(0.0, m_phase, 1.0), hiCol);
    shimmer.setColorAt(qBound(0.0, m_phase + 0.18, 1.0), baseCol);

    for (int i = 0; i < count; ++i) {
        const qreal cx = plotRect.left() + (i + 0.5) * step;
        const qreal ratio = kSkeletonHeights[i];
        const qreal bodyH = qMax(18.0, plotRect.height() * (0.14 + (i % 4) * 0.05));
        const qreal centerY = plotRect.bottom() - ratio * (plotRect.height() * 0.82) - 10.0;
        const qreal topY = qMax(plotRect.top() + 8.0, centerY - bodyH * 0.5);

        p.setPen(QPen(shimmer, 1.8));
        p.drawLine(QPointF(cx, qMax(plotRect.top() + 2.0, topY - 12.0)),
                   QPointF(cx, qMin(plotRect.bottom() - 2.0, topY + bodyH + 12.0)));

        p.setPen(Qt::NoPen);
        p.setBrush(shimmer);
        p.drawRoundedRect(QRectF(cx - bodyW * 0.5, topY, bodyW, bodyH), 3.0, 3.0);
    }
}

void ChartSkeletonWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QColor baseCol = m_dark ? QColor(QStringLiteral("#22261C")) : QColor(QStringLiteral("#E5E7DC"));
    const QColor hiCol = m_dark ? QColor(QStringLiteral("#343B29")) : QColor(QStringLiteral("#F3F6E6"));
    const QColor gridCol = m_dark ? QColor(QStringLiteral("#1F241A")) : QColor(QStringLiteral("#ECEEE6"));

    const QRectF plotRect(74.0, 14.0, qMax(80.0, width() - 96.0), qMax(80.0, height() - 44.0));
    drawAxesSkeleton(p, plotRect, baseCol, gridCol);
    drawCandleSkeleton(p, plotRect, baseCol, hiCol);

    const QString msg = m_symbol.isEmpty()
                            ? QStringLiteral("Reconstruction du graphique en cours...")
                            : QStringLiteral("Reconstruction de %1 en cours...").arg(m_symbol);
    const QRectF pill(plotRect.center().x() - 145.0, plotRect.center().y() - 16.0, 290.0, 32.0);
    p.setBrush(m_dark ? QColor(20, 22, 17, 228) : QColor(255, 255, 255, 232));
    p.setPen(QPen(m_dark ? QColor(QStringLiteral("#323828")) : QColor(QStringLiteral("#D4D8C8")), 1.0));
    p.drawRoundedRect(pill, 16.0, 16.0);

    p.setFont(QFont(QStringLiteral("DM Sans"), 9, QFont::DemiBold));
    p.setPen(m_dark ? QColor(QStringLiteral("#E2FA3A")) : QColor(QStringLiteral("#11130C")));
    p.drawText(pill, Qt::AlignCenter, msg);
}
