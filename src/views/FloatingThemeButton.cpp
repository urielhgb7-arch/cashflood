/**
 * @file FloatingThemeButton.cpp
 * @brief Implémentation du bouton circulaire flottant et animé clair/sombre (B1).
 * @author Groupe 08
 */

#include "views/FloatingThemeButton.h"

#include <QEasingCurve>
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QtMath>

FloatingThemeButton::FloatingThemeButton(QWidget *parent)
    : QAbstractButton(parent)
    , m_spinAnim(new QPropertyAnimation(this, "spinAngle", this))
    , m_morphAnim(new QPropertyAnimation(this, "darkFactor", this))
{
    setFixedSize(52, 52);
    setCursor(Qt::PointingHandCursor);
    setToolTip(QStringLiteral("Basculer thème clair / sombre (Ctrl+T)"));

    m_spinAnim->setDuration(360);
    m_spinAnim->setEasingCurve(QEasingCurve::OutBack);

    m_morphAnim->setDuration(320);
    m_morphAnim->setEasingCurve(QEasingCurve::OutCubic);
}

QSize FloatingThemeButton::sizeHint() const
{
    return QSize(52, 52);
}

qreal FloatingThemeButton::spinAngle() const
{
    return m_spinAngle;
}

void FloatingThemeButton::setSpinAngle(qreal angle)
{
    m_spinAngle = angle;
    update();
}

qreal FloatingThemeButton::darkFactor() const
{
    return m_darkFactor;
}

void FloatingThemeButton::setDarkFactor(qreal factor)
{
    m_darkFactor = factor;
    update();
}

void FloatingThemeButton::setDarkState(bool dark, bool animate)
{
    if (!animate) {
        m_spinAnim->stop();
        m_morphAnim->stop();
        m_darkFactor = dark ? 1.0 : 0.0;
        m_spinAngle = 0.0;
        update();
        return;
    }

    m_spinAnim->stop();
    m_spinAnim->setStartValue(0.0);
    m_spinAnim->setEndValue(dark ? 180.0 : -180.0);
    m_spinAnim->start();

    m_morphAnim->stop();
    m_morphAnim->setStartValue(m_darkFactor);
    m_morphAnim->setEndValue(dark ? 1.0 : 0.0);
    m_morphAnim->start();
}

void FloatingThemeButton::enterEvent(QEvent *event)
{
    m_hovered = true;
    update();
    QAbstractButton::enterEvent(event);
}

void FloatingThemeButton::leaveEvent(QEvent *event)
{
    m_hovered = false;
    update();
    QAbstractButton::leaveEvent(event);
}

void FloatingThemeButton::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF r = rect();
    const qreal margin = m_hovered ? 2.0 : 4.0;
    const QRectF circle = r.adjusted(margin, margin, -margin, -margin);

    // Ombre douce portée sous le bouton flottant
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, m_hovered ? 52 : 34));
    p.drawEllipse(circle.translated(0, 2.5));

    // Couleur interpolée entre Mode Clair (ardoise profonde) et Mode Sombre (émeraude lumineux)
    const QColor lightBg(QStringLiteral("#0F172A"));
    const QColor darkBg(QStringLiteral("#14B8A6"));
    const QColor bg(
        qRound(lightBg.red() + (darkBg.red() - lightBg.red()) * m_darkFactor),
        qRound(lightBg.green() + (darkBg.green() - lightBg.green()) * m_darkFactor),
        qRound(lightBg.blue() + (darkBg.blue() - lightBg.blue()) * m_darkFactor));

    p.setBrush(bg);
    p.setPen(QPen(QColor(255, 255, 255, m_hovered ? 140 : 70), 1.6));
    p.drawEllipse(circle);

    // Symbole soleil / lune centré avec rotation dynamique
    p.save();
    p.translate(circle.center());
    p.rotate(m_spinAngle);

    if (m_darkFactor >= 0.5) {
        // Icône Soleil pour repasser en mode clair
        const QColor sunCol(QStringLiteral("#042F2E"));
        p.setPen(QPen(sunCol, 2.0, Qt::SolidLine, Qt::RoundCap));
        p.setBrush(sunCol);
        p.drawEllipse(QPointF(0, 0), 4.6, 4.6);
        for (int i = 0; i < 8; ++i) {
            const qreal a = i * M_PI / 4.0;
            p.drawLine(QPointF(qCos(a) * 7.4, qSin(a) * 7.4),
                       QPointF(qCos(a) * 10.2, qSin(a) * 10.2));
        }
    } else {
        // Croissant de lune centré visuellement dans le disque
        QPainterPath moon;
        moon.addEllipse(QPointF(-0.5, 0.0), 8.2, 8.2);
        QPainterPath cutout;
        cutout.addEllipse(QPointF(4.2, -3.4), 6.6, 6.6);
        moon = moon.subtracted(cutout);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(QStringLiteral("#F8FAFC")));
        p.drawPath(moon);
    }

    p.restore();
}
