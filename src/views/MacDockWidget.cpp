/**
 * @file MacDockWidget.cpp
 * @brief Implémentation du Dock macOS (courbe cosinus, capsule vitrée, indicateur actif Volt).
 * @author Groupe 08
 */

#include "views/MacDockWidget.h"

#include <QFont>
#include <QFontMetrics>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QTimer>
#include <QtMath>

namespace {

constexpr int kBaseIconSize = 42;
constexpr int kIconSpacing = 8;
constexpr int kDockPadX = 12;
constexpr int kCapsuleHeight = 60;
constexpr int kTopHeadroom = 38;
constexpr qreal kMaxScale = 1.38;
constexpr qreal kProximityRadius = 135.0;

} // namespace

MacDockWidget::MacDockWidget(QWidget *parent)
    : QWidget(parent)
    , m_animTimer(new QTimer(this))
{
    setAttribute(Qt::WA_TranslucentBackground, true);
    setMouseTracking(true);
    setCursor(Qt::PointingHandCursor);

    m_animTimer->setInterval(16);
    connect(m_animTimer, &QTimer::timeout, this, &MacDockWidget::stepAnimation);
}

void MacDockWidget::addPageItem(const QString &label,
                                const QString &tooltip,
                                UiIcons::Kind icon,
                                int pageIndex)
{
    Item item;
    item.label = label;
    item.tooltip = tooltip;
    item.icon = icon;
    item.pageIndex = pageIndex;
    m_items.append(item);
    updateGeometry();
    resize(sizeHint());
}

void MacDockWidget::addDivider()
{
    Item item;
    item.isDivider = true;
    m_items.append(item);
    updateGeometry();
    resize(sizeHint());
}

void MacDockWidget::addUtilityItem(const QString &label,
                                   const QString &tooltip,
                                   UiIcons::Kind icon,
                                   const QString &utilityKey)
{
    Item item;
    item.label = label;
    item.tooltip = tooltip;
    item.icon = icon;
    item.utilityKey = utilityKey;
    m_items.append(item);
    updateGeometry();
    resize(sizeHint());
}

void MacDockWidget::setActivePage(int pageIndex)
{
    if (m_activePage == pageIndex) {
        return;
    }
    m_activePage = pageIndex;
    update();
}

void MacDockWidget::setBadgeCount(int pageIndex, int count)
{
    for (Item &item : m_items) {
        if (!item.isDivider && item.pageIndex == pageIndex) {
            item.badgeCount = qMax(0, count);
        }
    }
    update();
}

void MacDockWidget::setThemeMode(ThemeMode mode)
{
    m_theme = mode;
    update();
}

void MacDockWidget::setAccentColors(const QColor &accent, const QColor &accentInk)
{
    if (accent.isValid()) {
        m_accent = accent;
    }
    if (accentInk.isValid()) {
        m_accentInk = accentInk;
    }
    update();
}

int MacDockWidget::preferredWidth() const
{
    int w = kDockPadX * 2;
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).isDivider) {
            w += 13;
        } else {
            w += kBaseIconSize;
        }
        if (i + 1 < m_items.size()) {
            w += kIconSpacing;
        }
    }
    return qMax(200, w + 48);
}

QSize MacDockWidget::sizeHint() const
{
    return QSize(preferredWidth(), kTopHeadroom + kCapsuleHeight + 8);
}

void MacDockWidget::mouseMoveEvent(QMouseEvent *event)
{
    m_mouseInside = true;
    updateTargets(event->pos().x());
    const int hit = hitTest(event->pos());
    if (hit != m_hoveredIndex) {
        m_hoveredIndex = hit;
        setCursor(hit >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
    }
    if (!m_animTimer->isActive()) {
        m_animTimer->start();
    }
    update();
    QWidget::mouseMoveEvent(event);
}

void MacDockWidget::leaveEvent(QEvent *event)
{
    m_mouseInside = false;
    m_hoveredIndex = -1;
    for (Item &item : m_items) {
        item.targetScale = 1.0;
    }
    if (!m_animTimer->isActive()) {
        m_animTimer->start();
    }
    update();
    QWidget::leaveEvent(event);
}

void MacDockWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    const int idx = hitTest(event->pos());
    if (idx < 0 || idx >= m_items.size()) {
        event->ignore();
        return;
    }
    const Item &it = m_items.at(idx);
    if (!it.isDivider) {
        if (it.pageIndex >= 0) {
            setActivePage(it.pageIndex);
            emit pageSelected(it.pageIndex);
        } else if (!it.utilityKey.isEmpty()) {
            emit utilityTriggered(it.utilityKey);
        }
    }
}

void MacDockWidget::updateTargets(int mouseX)
{
    for (Item &item : m_items) {
        if (item.isDivider || item.hitRect.isEmpty()) {
            item.targetScale = 1.0;
            continue;
        }
        const qreal centerX = item.hitRect.center().x();
        const qreal dist = qAbs(static_cast<qreal>(mouseX) - centerX);
        if (dist < kProximityRadius) {
            const qreal factor = 0.5 * (1.0 + qCos((M_PI * dist) / kProximityRadius));
            item.targetScale = 1.0 + (kMaxScale - 1.0) * factor;
        } else {
            item.targetScale = 1.0;
        }
    }
}

void MacDockWidget::stepAnimation()
{
    bool anyMoving = false;
    for (Item &item : m_items) {
        const qreal diff = item.targetScale - item.currentScale;
        if (qAbs(diff) < 0.004) {
            item.currentScale = item.targetScale;
        } else {
            item.currentScale += diff * 0.28;
            anyMoving = true;
        }
    }
    update();
    if (!anyMoving) {
        m_animTimer->stop();
    }
}

int MacDockWidget::hitTest(const QPoint &pos) const
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (!m_items.at(i).isDivider && m_items.at(i).hitRect.contains(pos)) {
            return i;
        }
    }
    return -1;
}

void MacDockWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const bool dark = (m_theme == ThemeMode::Dark);
    const QColor capsuleBg = dark ? QColor(20, 22, 17, 232) : QColor(255, 255, 255, 234);
    const QColor capsuleBorder = dark ? QColor(243, 245, 238, 42) : QColor(17, 19, 12, 34);
    const QColor iconCardBg = dark ? QColor(29, 32, 24) : QColor(248, 248, 244);
    const QColor iconCardBorder = dark ? QColor(243, 245, 238, 26) : QColor(17, 19, 12, 24);
    const QColor iconFg = dark ? QColor(QStringLiteral("#F3F5EE")) : QColor(QStringLiteral("#11130C"));
    const QColor activeBg = m_accent;
    const QColor activeFg = m_accentInk;
    const QColor dividerCol = dark ? QColor(243, 245, 238, 40) : QColor(17, 19, 12, 34);

    // Calcule la largeur totale dynamique pendant l'effet loupe
    qreal contentW = kDockPadX * 2.0;
    for (int i = 0; i < m_items.size(); ++i) {
        const Item &it = m_items.at(i);
        contentW += it.isDivider ? 9.0 : (kBaseIconSize * it.currentScale);
        if (i + 1 < m_items.size()) {
            contentW += kIconSpacing;
        }
    }

    const qreal capX = (width() - contentW) / 2.0;
    const qreal capY = kTopHeadroom;
    const QRectF capsule(capX, capY, contentW, kCapsuleHeight);

    // Ombre douce sous le Dock
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, dark ? 95 : 28));
    p.drawRoundedRect(capsule.translated(0, 4), 20.0, 20.0);

    // Capsule vitree
    p.setBrush(capsuleBg);
    p.setPen(QPen(capsuleBorder, 1.1));
    p.drawRoundedRect(capsule, 19.0, 19.0);

    // Dessin des icones ancrees sur la ligne basse du dock
    qreal cursorX = capX + kDockPadX;
    const qreal baselineY = capY + kCapsuleHeight - 10.0;

    for (int i = 0; i < m_items.size(); ++i) {
        Item &it = m_items[i];
        if (it.isDivider) {
            const qreal divX = cursorX + 4.0;
            p.setPen(QPen(dividerCol, 1.4));
            p.drawLine(QPointF(divX, capY + 14.0), QPointF(divX, capY + kCapsuleHeight - 14.0));
            it.hitRect = QRectF();
            cursorX += 9.0 + kIconSpacing;
            continue;
        }

        const qreal sz = kBaseIconSize * it.currentScale;
        const qreal lift = (it.currentScale - 1.0) * 18.0;
        const QRectF iconRect(cursorX, baselineY - sz - lift, sz, sz);
        it.hitRect = iconRect.adjusted(-3, -6, 3, 6);

        const bool isActive = (it.pageIndex >= 0 && it.pageIndex == m_activePage);
        const bool isExport = (!isActive && it.utilityKey == QStringLiteral("export"));
        const QColor exportTint = dark
                                      ? QColor(activeBg.red(), activeBg.green(), activeBg.blue(), 42)
                                      : QColor(activeBg.red(), activeBg.green(), activeBg.blue(), 48);
        const QColor cardFill = isActive
                                    ? activeBg
                                    : (isExport ? exportTint : iconCardBg);
        const QColor cardBorder = isActive
                                      ? activeBg.darker(115)
                                      : (isExport ? activeBg : iconCardBorder);
        const QColor glyphColor = isActive
                                      ? activeFg
                                      : (isExport ? (dark ? activeBg : QColor(QStringLiteral("#11130C"))) : iconFg);
        p.setBrush(cardFill);
        p.setPen(QPen(cardBorder, isExport ? 1.3 : 1.0));
        p.drawRoundedRect(iconRect, 11.0 * it.currentScale, 11.0 * it.currentScale);

        const int glyphPx = qRound(20.0 * it.currentScale);
        const QIcon ico = UiIcons::icon(it.icon, glyphColor, glyphPx);
        const QPixmap pix = ico.pixmap(glyphPx, glyphPx);
        p.drawPixmap(QRectF(iconRect.center().x() - glyphPx / 2.0,
                            iconRect.center().y() - glyphPx / 2.0,
                            glyphPx,
                            glyphPx),
                     pix,
                     pix.rect());

        // Point lumineux actif sous l'icone courante
        if (isActive) {
            p.setPen(Qt::NoPen);
            p.setBrush(activeBg);
            p.drawEllipse(QPointF(iconRect.center().x(), capY + kCapsuleHeight - 4.5), 2.5, 2.5);
        }

        // Badge rouge d'alerte (ex: depassements budgets / dettes)
        if (it.badgeCount > 0) {
            const QString badgeTxt = QString::number(qMin(99, it.badgeCount));
            const QRectF badgeRect(iconRect.right() - 12.0, iconRect.top() - 4.0, 16.0, 16.0);
            p.setBrush(QColor(QStringLiteral("#DC2626")));
            p.setPen(QPen(capsuleBg, 1.5));
            p.drawEllipse(badgeRect);
            QFont bf = font();
            bf.setPointSize(7);
            bf.setBold(true);
            p.setFont(bf);
            p.setPen(Qt::white);
            p.drawText(badgeRect, Qt::AlignCenter, badgeTxt);
        }

        cursorX += sz + kIconSpacing;
    }

    // Bulle tooltip nette au-dessus de l'icone survolee
    if (m_hoveredIndex >= 0 && m_hoveredIndex < m_items.size()) {
        const Item &hovered = m_items.at(m_hoveredIndex);
        if (!hovered.isDivider && !hovered.label.isEmpty()) {
            QFont tf(QStringLiteral("DM Sans"), 9, QFont::DemiBold);
            p.setFont(tf);
            const QFontMetrics fm(tf);
            const QString txt = hovered.label;
            const int tw = fm.horizontalAdvance(txt) + 18;
            const int th = 24;
            const qreal tx = qBound(4.0, hovered.hitRect.center().x() - tw / 2.0, static_cast<qreal>(width() - tw - 4));
            const qreal ty = qMax(2.0, hovered.hitRect.top() - th - 6.0);
            const QRectF bubble(tx, ty, tw, th);

            p.setPen(QPen(activeBg, 1.0));
            p.setBrush(QColor(QStringLiteral("#11130C")));
            p.drawRoundedRect(bubble, 7.0, 7.0);
            p.setPen(QColor(QStringLiteral("#F3F5EE")));
            p.drawText(bubble, Qt::AlignCenter, txt);
        }
    }
}
