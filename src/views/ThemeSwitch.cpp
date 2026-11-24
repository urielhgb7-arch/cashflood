/**
 * @file ThemeSwitch.cpp
 * @brief Implémentation du bouton switch animé clair/sombre (B1).
 * @author Groupe 08
 */

#include "views/ThemeSwitch.h"

#include <QEasingCurve>
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>

ThemeSwitch::ThemeSwitch(QWidget *parent)
    : QAbstractButton(parent)
    , m_animation(new QPropertyAnimation(this, "thumbPosition", this))
{
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    m_animation->setDuration(160);
    m_animation->setEasingCurve(QEasingCurve::OutCubic);

    connect(this, &QAbstractButton::toggled, this, [this](bool checked) {
        m_animation->stop();
        m_animation->setStartValue(m_thumbPosition);
        m_animation->setEndValue(checked ? 1.0 : 0.0);
        m_animation->start();
    });
}

QSize ThemeSwitch::sizeHint() const
{
    return QSize(180, 36);
}

qreal ThemeSwitch::thumbPosition() const
{
    return m_thumbPosition;
}

void ThemeSwitch::setThumbPosition(qreal pos)
{
    m_thumbPosition = pos;
    update();
}

void ThemeSwitch::setDarkChecked(bool dark, bool animate)
{
    blockSignals(true);
    setChecked(dark);
    blockSignals(false);

    if (!animate) {
        m_animation->stop();
        m_thumbPosition = dark ? 1.0 : 0.0;
        update();
    } else {
        m_animation->stop();
        m_animation->setStartValue(m_thumbPosition);
        m_animation->setEndValue(dark ? 1.0 : 0.0);
        m_animation->start();
    }
}

void ThemeSwitch::checkStateSet()
{
    QAbstractButton::checkStateSet();
}

void ThemeSwitch::nextCheckState()
{
    setChecked(!isChecked());
}

void ThemeSwitch::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const bool dark = isChecked();
    const QRectF r = rect();

    // Fond de carte discret au survol
    if (underMouse()) {
        p.setPen(Qt::NoPen);
        p.setBrush(dark ? QColor(QStringLiteral("#1E293B")) : QColor(QStringLiteral("#F4F4F5")));
        p.drawRoundedRect(r.adjusted(1, 1, -1, -1), 8, 8);
    }

    // Libellé clair à gauche
    QFont labelFont = font();
    labelFont.setWeight(QFont::DemiBold);
    p.setFont(labelFont);
    p.setPen(dark ? QColor(QStringLiteral("#E2E8F0")) : QColor(QStringLiteral("#27272A")));
    const QRectF textRect(10, 0, r.width() - 64, r.height());
    p.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter,
               dark ? QStringLiteral("Mode sombre") : QStringLiteral("Mode clair"));

    // Piste du switch (44x24px) alignée à droite
    const qreal trackW = 44.0;
    const qreal trackH = 24.0;
    const qreal trackX = r.right() - trackW - 8.0;
    const qreal trackY = (r.height() - trackH) / 2.0;
    const QRectF trackRect(trackX, trackY, trackW, trackH);

    const QColor offColor(QStringLiteral("#CBD5E1"));
    const QColor onColor(QStringLiteral("#0D9488"));
    const QColor trackColor(
        qRound(offColor.red() + (onColor.red() - offColor.red()) * m_thumbPosition),
        qRound(offColor.green() + (onColor.green() - offColor.green()) * m_thumbPosition),
        qRound(offColor.blue() + (onColor.blue() - offColor.blue()) * m_thumbPosition));

    p.setPen(Qt::NoPen);
    p.setBrush(trackColor);
    p.drawRoundedRect(trackRect, trackH / 2.0, trackH / 2.0);

    // Curseur circulaire glissant (18x18px)
    const qreal thumbSize = 18.0;
    const qreal travel = trackW - thumbSize - 6.0;
    const qreal thumbX = trackX + 3.0 + travel * m_thumbPosition;
    const qreal thumbY = trackY + 3.0;
    const QRectF thumbRect(thumbX, thumbY, thumbSize, thumbSize);

    p.setBrush(QColor(Qt::white));
    p.drawEllipse(thumbRect);

    // Mini icône Soleil (clair) ou Lune (sombre) dans le curseur
    const QPointF c = thumbRect.center();
    if (dark) {
        p.setBrush(QColor(QStringLiteral("#0F766E")));
        p.drawEllipse(c, 4.2, 4.2);
        p.setBrush(QColor(Qt::white));
        p.drawEllipse(c + QPointF(2.0, -1.2), 3.4, 3.4);
    } else {
        p.setBrush(QColor(QStringLiteral("#F59E0B")));
        p.drawEllipse(c, 3.8, 3.8);
    }
}
