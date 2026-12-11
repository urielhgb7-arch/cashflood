/**
 * @file AnimatedGroupCard.cpp
 * @brief Implémentation des cartes de groupes animées pour Transactions et Bourse BRVM.
 * @author Groupe 08
 */

#include "views/AnimatedGroupCard.h"

#include <QEasingCurve>
#include <QEvent>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariant>
#include <QVariantAnimation>

AnimatedGroupCard::AnimatedGroupCard(const QString &title,
                                     const QString &countBadge,
                                     const QString &rightSummary,
                                     const QColor &accentColor,
                                     const QColor &summaryColor,
                                     int animDelayMs,
                                     QWidget *parent)
    : QFrame(parent)
{
    setProperty("groupCard", true);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_header = new QFrame(this);
    m_header->setProperty("groupHeader", true);
    m_header->setCursor(Qt::PointingHandCursor);
    m_header->installEventFilter(this);

    auto *hLay = new QHBoxLayout(m_header);
    hLay->setContentsMargins(12, 9, 14, 9);
    hLay->setSpacing(9);

    auto *stripe = new QFrame(m_header);
    stripe->setFixedSize(4, 18);
    stripe->setStyleSheet(QStringLiteral("background-color: %1; border-radius: 2px; border: none;")
                              .arg(accentColor.isValid() ? accentColor.name() : QStringLiteral("#64748B")));

    m_chevronLabel = new QLabel(QStringLiteral("▾"), m_header);
    m_chevronLabel->setStyleSheet(QStringLiteral("background: transparent; font-weight: 700;"));

    auto *titleLbl = new QLabel(title, m_header);
    titleLbl->setStyleSheet(QStringLiteral("background: transparent; font-weight: 700; font-size: 13px;"));

    auto *countLbl = new QLabel(countBadge, m_header);
    countLbl->setProperty("badge", QStringLiteral("neutral"));

    auto *sumLbl = new QLabel(rightSummary, m_header);
    sumLbl->setProperty("mono", true);
    sumLbl->setStyleSheet(QStringLiteral("background: transparent; font-weight: 700; color: %1;")
                              .arg(summaryColor.name()));

    hLay->addWidget(stripe);
    hLay->addWidget(m_chevronLabel);
    hLay->addWidget(titleLbl);
    hLay->addWidget(countLbl);
    hLay->addStretch();
    hLay->addWidget(sumLbl);

    m_body = new QWidget(this);
    m_bodyLayout = new QVBoxLayout(m_body);
    m_bodyLayout->setContentsMargins(0, 0, 0, 0);
    m_bodyLayout->setSpacing(0);

    root->addWidget(m_header);
    root->addWidget(m_body);

    // Petite animation d'entree en fondu lors de la reorganisation par groupe
    if (animDelayMs >= 0 && animDelayMs <= 280) {
        auto *fx = new QGraphicsOpacityEffect(this);
        fx->setOpacity(0.15);
        setGraphicsEffect(fx);

        auto startAnim = [this, fx]() {
            if (graphicsEffect() != fx) {
                return;
            }
            auto *anim = new QVariantAnimation(this);
            anim->setDuration(210);
            anim->setStartValue(0.15);
            anim->setEndValue(1.0);
            anim->setEasingCurve(QEasingCurve::OutCubic);
            connect(anim, &QVariantAnimation::valueChanged, this, [fx](const QVariant &v) {
                fx->setOpacity(v.toReal());
            });
            connect(anim, &QVariantAnimation::finished, this, [this]() {
                setGraphicsEffect(nullptr);
            });
            anim->start(QAbstractAnimation::DeleteWhenStopped);
        };

        if (animDelayMs == 0) {
            QTimer::singleShot(0, this, startAnim);
        } else {
            QTimer::singleShot(animDelayMs, this, startAnim);
        }
    }
}

void AnimatedGroupCard::addRowWidget(QWidget *rowWidget)
{
    if (rowWidget != nullptr) {
        m_bodyLayout->addWidget(rowWidget);
    }
}

void AnimatedGroupCard::setExpanded(bool expanded)
{
    if (m_expanded == expanded) {
        return;
    }
    m_expanded = expanded;
    m_chevronLabel->setText(m_expanded ? QStringLiteral("▾") : QStringLiteral("▸"));

    const int targetH = qMax(0, m_body->sizeHint().height());
    auto *anim = new QVariantAnimation(this);
    anim->setDuration(190);
    anim->setEasingCurve(QEasingCurve::OutCubic);
    if (m_expanded) {
        m_body->setVisible(true);
        anim->setStartValue(0);
        anim->setEndValue(targetH);
    } else {
        anim->setStartValue(m_body->height());
        anim->setEndValue(0);
    }
    connect(anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_body->setMaximumHeight(v.toInt());
    });
    connect(anim, &QVariantAnimation::finished, this, [this]() {
        if (m_expanded) {
            m_body->setMaximumHeight(QWIDGETSIZE_MAX);
        } else {
            m_body->setVisible(false);
        }
    });
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

bool AnimatedGroupCard::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_header && event->type() == QEvent::MouseButtonRelease) {
        setExpanded(!m_expanded);
        return true;
    }
    return QFrame::eventFilter(watched, event);
}
