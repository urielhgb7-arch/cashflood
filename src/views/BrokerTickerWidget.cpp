/**
 * @file BrokerTickerWidget.cpp
 * @brief Implémentation du ruban boursier défilant en continu façon broker.
 * @author Groupe 08
 */

#include "views/BrokerTickerWidget.h"

#include <QFont>
#include <QFontMetrics>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QTimer>
#include <QToolTip>
#include <QWheelEvent>

#include <cmath>

namespace {

constexpr int kBadgeWidth = 112;
constexpr int kItemPadding = 22;
constexpr qreal kStepPixels = 1.05;

/** @brief Dimensions horizontales pré-calculées d'une puce du bandeau broker. */
struct TickerLayoutMetrics
{
    int symW = 0;
    int priceW = 0;
    int chgW = 0;
    int chipW = 0;
    int totalStep = 0;
};

/** @brief Calcule les largeurs de rendu d'une puce actif + cours + variation. */
TickerLayoutMetrics computeItemMetrics(const BrokerTickerItem &it,
                                       const QFontMetrics &symFm,
                                       const QFontMetrics &priceFm,
                                       const QFontMetrics &chgFm)
{
    TickerLayoutMetrics m;
    m.symW = symFm.horizontalAdvance(it.symbol);
    m.priceW = priceFm.horizontalAdvance(it.priceText);
    m.chgW = it.hasData ? (chgFm.horizontalAdvance(it.changeText) + 24) : 0;
    m.chipW = m.symW + m.priceW + m.chgW + kItemPadding + 14;
    m.totalStep = m.chipW + 10;
    return m;
}

/** @brief Dessine une puce individuelle dans le bandeau défilant des marchés. */
void drawTickerChip(QPainter &p,
                    const BrokerTickerItem &it,
                    const TickerLayoutMetrics &m,
                    qreal curX,
                    int widgetHeight,
                    bool isItemHover,
                    const QFont &symFont,
                    const QFont &priceFont,
                    const QFont &chgFont)
{
    const QRectF chipRect(curX, 4.0, m.chipW, widgetHeight - 8.0);
    if (isItemHover) {
        p.setBrush(QColor(QStringLiteral("#23281B")));
        p.setPen(QPen(QColor(QStringLiteral("#D4F026")), 1.0));
        p.drawRoundedRect(chipRect, 6.0, 6.0);
    }

    qreal textX = curX + 8.0;
    p.setFont(symFont);
    p.setPen(isItemHover ? QColor(QStringLiteral("#E2FA3A")) : QColor(QStringLiteral("#F3F5EE")));
    p.drawText(QRectF(textX, 4.0, m.symW + 4.0, widgetHeight - 8.0),
               Qt::AlignVCenter | Qt::AlignLeft, it.symbol);
    textX += m.symW + 8.0;

    p.setFont(priceFont);
    p.setPen(QColor(QStringLiteral("#CBD5C0")));
    p.drawText(QRectF(textX, 4.0, m.priceW + 4.0, widgetHeight - 8.0),
               Qt::AlignVCenter | Qt::AlignLeft, it.priceText);
    textX += m.priceW + 8.0;

    if (it.hasData) {
        const QRectF pillRect(textX, (widgetHeight - 20.0) / 2.0, m.chgW, 20.0);
        p.setBrush(it.isUp ? QColor(QStringLiteral("#064E3B")) : QColor(QStringLiteral("#7F1D1D")));
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(pillRect, 5.0, 5.0);

        const QColor chgCol = it.isUp ? QColor(QStringLiteral("#34D399")) : QColor(QStringLiteral("#FCA5A5"));
        p.setBrush(chgCol);
        const qreal tx = pillRect.left() + 8.0;
        const qreal ty = pillRect.center().y();
        QPolygonF tri;
        if (it.isUp) {
            tri << QPointF(tx, ty - 3.0) << QPointF(tx - 3.5, ty + 2.5) << QPointF(tx + 3.5, ty + 2.5);
        } else {
            tri << QPointF(tx, ty + 3.0) << QPointF(tx - 3.5, ty - 2.5) << QPointF(tx + 3.5, ty - 2.5);
        }
        p.drawPolygon(tri);

        p.setFont(chgFont);
        p.setPen(chgCol);
        p.drawText(pillRect.adjusted(13.0, 0.0, -4.0, 0.0), Qt::AlignCenter, it.changeText);
    }

    p.setPen(QPen(QColor(QStringLiteral("#2B3023")), 1.0));
    p.drawLine(QPointF(curX + m.chipW + 5.0, 10.0), QPointF(curX + m.chipW + 5.0, widgetHeight - 10.0));
}

} // namespace

BrokerTickerWidget::BrokerTickerWidget(QWidget *parent)
    : QWidget(parent)
{
    setFixedHeight(38);
    setMouseTracking(true);
    setCursor(Qt::PointingHandCursor);
    setToolTip(QStringLiteral("Flux continu des marchés : survolez pour figer, cliquez pour ouvrir le graphique"));

    m_timer = new QTimer(this);
    m_timer->setInterval(16);
    connect(m_timer, &QTimer::timeout, this, &BrokerTickerWidget::onStep);
    m_timer->start();
}

void BrokerTickerWidget::setItems(const QList<BrokerTickerItem> &items)
{
    m_items = items;
    m_stripWidth = measureStripWidth();
    if (m_stripWidth > 0 && m_offset >= m_stripWidth) {
        m_offset = std::fmod(m_offset, static_cast<qreal>(m_stripWidth));
    } else if (m_stripWidth <= 0) {
        m_offset = 0.0;
    }
    update();
}

void BrokerTickerWidget::setRunning(bool running)
{
    m_running = running;
    if (m_running) {
        if (!m_timer->isActive()) {
            m_timer->start();
        }
    } else {
        m_timer->stop();
    }
    update();
}

void BrokerTickerWidget::onStep()
{
    if (!m_running || m_hovered || m_items.isEmpty() || m_stripWidth <= 0) {
        return;
    }
    m_offset += kStepPixels;
    if (m_offset >= m_stripWidth) {
        m_offset -= m_stripWidth;
    }
    update();
}

int BrokerTickerWidget::measureStripWidth() const
{
    if (m_items.isEmpty()) {
        return 0;
    }
    const QFontMetrics symFm(QFont(QStringLiteral("Outfit"), 9, QFont::Bold));
    const QFontMetrics priceFm(QFont(QStringLiteral("IBM Plex Mono"), 9, QFont::Medium));
    const QFontMetrics chgFm(QFont(QStringLiteral("IBM Plex Mono"), 8, QFont::Bold));
    int total = 0;
    for (const BrokerTickerItem &it : m_items) {
        total += computeItemMetrics(it, symFm, priceFm, chgFm).totalStep;
    }
    return qMax(1, total);
}

QString BrokerTickerWidget::symbolAtPoint(const QPointF &pos) const
{
    for (const HitBox &hb : m_hitBoxes) {
        if (hb.rect.contains(pos)) {
            return hb.symbol;
        }
    }
    return QString();
}

void BrokerTickerWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF bgRect = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    p.setBrush(QColor(QStringLiteral("#11130C")));
    p.setPen(QPen(QColor(QStringLiteral("#262B20")), 1.0));
    p.drawRoundedRect(bgRect, 10.0, 10.0);

    const QRectF trackRect(kBadgeWidth + 6.0, 2.0, qMax(40.0, width() - kBadgeWidth - 12.0), height() - 4.0);
    m_hitBoxes.clear();

    if (m_items.isEmpty()) {
        p.setFont(QFont(QStringLiteral("DM Sans"), 9));
        p.setPen(QColor(QStringLiteral("#9EA999")));
        p.drawText(trackRect, Qt::AlignVCenter | Qt::AlignLeft,
                   QStringLiteral("Chargement des cotations boursières en continu..."));
    } else {
        p.save();
        p.setClipRect(trackRect);
        const QFont symFont(QStringLiteral("Outfit"), 9, QFont::Bold);
        const QFont priceFont(QStringLiteral("IBM Plex Mono"), 9, QFont::Medium);
        const QFont chgFont(QStringLiteral("IBM Plex Mono"), 8, QFont::Bold);
        const QFontMetrics symFm(symFont);
        const QFontMetrics priceFm(priceFont);
        const QFontMetrics chgFm(chgFont);

        const qreal limitX = trackRect.right();
        const int strip = qMax(1, m_stripWidth);
        for (qreal loopX = trackRect.left() - m_offset; loopX < limitX; loopX += strip) {
            qreal curX = loopX;
            for (const BrokerTickerItem &it : m_items) {
                const TickerLayoutMetrics m = computeItemMetrics(it, symFm, priceFm, chgFm);
                const QRectF chipRect(curX, 4.0, m.chipW, height() - 8.0);
                if (chipRect.right() >= trackRect.left() && chipRect.left() <= limitX) {
                    const bool isItemHover = (!m_hoveredSymbol.isEmpty() && m_hoveredSymbol == it.symbol);
                    drawTickerChip(p, it, m, curX, height(), isItemHover, symFont, priceFont, chgFont);
                    m_hitBoxes.append({chipRect.intersected(trackRect), it.symbol});
                }
                curX += m.totalStep;
            }
        }
        p.restore();
    }

    const QRectF badgeRect(6.0, 6.0, kBadgeWidth - 6.0, height() - 12.0);
    p.setBrush(QColor(QStringLiteral("#1D2118")));
    p.setPen(QPen(QColor(QStringLiteral("#2F3626")), 1.0));
    p.drawRoundedRect(badgeRect, 7.0, 7.0);

    const bool activeStream = m_running && !m_hovered;
    p.setBrush(activeStream ? QColor(QStringLiteral("#D4F026")) : QColor(QStringLiteral("#F59E0B")));
    p.setPen(Qt::NoPen);
    p.drawEllipse(QPointF(badgeRect.left() + 12.0, badgeRect.center().y()), 4.0, 4.0);

    p.setFont(QFont(QStringLiteral("IBM Plex Mono"), 8, QFont::Bold));
    p.setPen(activeStream ? QColor(QStringLiteral("#E2FA3A")) : QColor(QStringLiteral("#FCD34D")));
    p.drawText(badgeRect.adjusted(20.0, 0.0, -4.0, 0.0),
               Qt::AlignVCenter | Qt::AlignLeft,
               activeStream ? QStringLiteral("FLUX LIVE") : QStringLiteral("PAUSE"));
}

void BrokerTickerWidget::enterEvent(QEvent *event)
{
    m_hovered = true;
    update();
    QWidget::enterEvent(event);
}

void BrokerTickerWidget::leaveEvent(QEvent *event)
{
    m_hovered = false;
    m_hoveredSymbol.clear();
    update();
    QWidget::leaveEvent(event);
}

void BrokerTickerWidget::mouseMoveEvent(QMouseEvent *event)
{
    const QString sym = symbolAtPoint(event->pos());
    if (sym != m_hoveredSymbol) {
        m_hoveredSymbol = sym;
        update();
    }
    if (!sym.isEmpty()) {
        QToolTip::showText(event->globalPos(),
                           QStringLiteral("Cliquer pour afficher %1 sur le graphique").arg(sym),
                           this);
    }
    QWidget::mouseMoveEvent(event);
}

void BrokerTickerWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        const QString sym = symbolAtPoint(event->pos());
        if (!sym.isEmpty()) {
            emit symbolClicked(sym);
        }
    }
    QWidget::mouseReleaseEvent(event);
}

void BrokerTickerWidget::wheelEvent(QWheelEvent *event)
{
    if (m_stripWidth > 0) {
        const int delta = event->angleDelta().y() != 0 ? event->angleDelta().y() : event->angleDelta().x();
        m_offset -= static_cast<qreal>(delta) * 0.35;
        while (m_offset < 0.0) {
            m_offset += m_stripWidth;
        }
        m_offset = std::fmod(m_offset, static_cast<qreal>(m_stripWidth));
        update();
        event->accept();
        return;
    }
    QWidget::wheelEvent(event);
}
