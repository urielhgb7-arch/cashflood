/**
 * @file FloatingThemeButton.cpp
 * @brief Implémentation du bouton Option A (38x38 px aligné) clair/sombre.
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
    setFixedSize(38, 38);
    setCursor(Qt::PointingHandCursor);
    setToolTip(QStringLiteral("Basculer thème clair / sombre (Ctrl+T)"));

    m_spinAnim->setDuration(360);
    m_spinAnim->setEasingCurve(QEasingCurve::OutBack);

    m_morphAnim->setDuration(300);
    m_morphAnim->setEasingCurve(QEasingCurve::OutCubic);
}

QSize FloatingThemeButton::sizeHint() const
{
    return QSize(38, 38);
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

    const QRectF box = rect().adjusted(1.0, 1.0, -1.0, -1.0);

    // En mode clair : bouton basalte #11130C avec croissant fin #EFEFE9
    // En mode sombre : bouton Volt Chartreuse #E2FA3A avec soleil #0C0F02
    const QColor lightBg(QStringLiteral("#11130C"));
    const QColor darkBg(QStringLiteral("#E2FA3A"));
    const QColor bg(
        qRound(lightBg.red() + (darkBg.red() - lightBg.red()) * m_darkFactor),
        qRound(lightBg.green() + (darkBg.green() - lightBg.green()) * m_darkFactor),
        qRound(lightBg.blue() + (darkBg.blue() - lightBg.blue()) * m_darkFactor));

    p.setBrush(bg);
    p.setPen(QPen(QColor(255, 255, 255, m_hovered ? 95 : 40), 1.2));
    p.drawRoundedRect(box, 9.0, 9.0);

    p.save();
    p.translate(box.center());
    p.rotate(m_spinAngle);

    if (m_darkFactor >= 0.5) {
        const QColor sunCol(QStringLiteral("#0C0F02"));
        p.setPen(QPen(sunCol, 1.8, Qt::SolidLine, Qt::RoundCap));
        p.setBrush(sunCol);
        p.drawEllipse(QPointF(0, 0), 3.6, 3.6);
        for (int i = 0; i < 8; ++i) {
            const qreal a = i * M_PI / 4.0;
            p.drawLine(QPointF(qCos(a) * 6.0, qSin(a) * 6.0),
                       QPointF(qCos(a) * 8.4, qSin(a) * 8.4));
        }
    } else {
        // Croissant geometrique fin et equilibre
        QPainterPath outer;
        outer.addEllipse(QPointF(0.0, 0.0), 7.2, 7.2);
        QPainterPath inner;
        inner.addEllipse(QPointF(3.8, -3.2), 6.2, 6.2);
        QPainterPath crescent = outer.subtracted(inner);

        p.setPen(Qt::NoPen);
        p.setBrush(QColor(QStringLiteral("#F3F5EE")));
        p.drawPath(crescent);
    }

    p.restore();
}
