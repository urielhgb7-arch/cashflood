/**
 * @file SankeyFlowWidget.cpp
 * @brief Implémentation du diagramme Sankey en courbes de Bézier cubiques.
 * @author Groupe 08
 */

#include "views/SankeyFlowWidget.h"

#include "utils/AppInfo.h"

#include <QFont>
#include <QPainter>
#include <QPainterPath>

SankeyFlowWidget::SankeyFlowWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(230);
}

void SankeyFlowWidget::setFlowData(qint64 totalIncome,
                                   const QList<CategoryTotal> &topExpenses,
                                   qint64 totalExpenses)
{
    m_income = qMax<qint64>(0, totalIncome);
    m_expenses = qMax<qint64>(0, totalExpenses);
    m_topExpenses = topExpenses;
    update();
}

void SankeyFlowWidget::setThemeMode(ThemeMode mode)
{
    m_theme = mode;
    update();
}

void SankeyFlowWidget::setPrivacyMode(bool enabled)
{
    m_privacy = enabled;
    update();
}

QSize SankeyFlowWidget::minimumSizeHint() const
{
    return QSize(420, 230);
}

void SankeyFlowWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const bool dark = (m_theme == ThemeMode::Dark);
    const QColor ink = dark ? QColor(QStringLiteral("#F3F5EE")) : QColor(QStringLiteral("#11130C"));
    const QColor muted = dark ? QColor(QStringLiteral("#8E9481")) : QColor(QStringLiteral("#6F7563"));

    QFont titleFont(QStringLiteral("Outfit"), 11, QFont::Bold);
    p.setFont(titleFont);
    p.setPen(ink);
    p.drawText(QRectF(12, 6, 260, 24), Qt::AlignLeft | Qt::AlignVCenter,
               QStringLiteral("Flux des revenus (Sankey)"));

    const qint64 totalFlow = qMax(m_income, m_expenses);
    if (totalFlow <= 0) {
        QFont body(QStringLiteral("DM Sans"), 10);
        p.setFont(body);
        p.setPen(muted);
        p.drawText(rect(), Qt::AlignCenter, QStringLiteral("Ajoutez des revenus et dépenses ce mois pour afficher le flux."));
        return;
    }

    QFont amtFont(QStringLiteral("IBM Plex Mono"), 9, QFont::Bold);
    const QString inTxt = m_privacy ? QStringLiteral("•••• XOF") : AppInfo::formatAmount(m_income);
    const QString outTxt = m_privacy ? QStringLiteral("•••• XOF") : AppInfo::formatAmount(m_expenses);
    const QString summaryLine = (m_expenses > m_income)
                                    ? QStringLiteral("Entrées : %1  |  Dépenses : %2 (Déficit)")
                                          .arg(inTxt, outTxt)
                                    : QStringLiteral("Entrées : %1  |  Sorties : %2")
                                          .arg(inTxt, outTxt);
    p.setFont(amtFont);
    p.setPen((m_expenses > m_income) ? QColor(QStringLiteral("#DC2626")) : ink);
    p.drawText(QRectF(270, 6, qMax<qreal>(120.0, width() - 284.0), 24),
               Qt::AlignRight | Qt::AlignVCenter,
               summaryLine);

    /**
     * @brief Branche de sortie du flux Sankey vers une catégorie ou l'épargne nette.
     */
    struct Branch
    {
        QString label;
        qint64 amount = 0;
        QColor color;
    };

    QList<Branch> branches;
    const QList<QColor> palette = {
        QColor(QStringLiteral("#EF4444")),
        QColor(QStringLiteral("#F59E0B")),
        QColor(QStringLiteral("#3B82F6")),
        QColor(QStringLiteral("#EC4899")),
        QColor(QStringLiteral("#8B5CF6"))
    };

    qint64 covered = 0;
    for (int i = 0; i < qMin(4, m_topExpenses.size()); ++i) {
        const CategoryTotal &ct = m_topExpenses.at(i);
        if (ct.total <= 0) {
            continue;
        }
        Branch b;
        b.label = ct.categoryName;
        b.amount = ct.total;
        const QColor parsedCol(ct.color);
        b.color = parsedCol.isValid() ? parsedCol : palette.at(i % palette.size());
        branches.append(b);
        covered += ct.total;
    }

    const qint64 otherExpenses = m_expenses - covered;
    if (otherExpenses > 0) {
        branches.append({QStringLiteral("Autres dépenses"), otherExpenses, QColor(QStringLiteral("#64748B"))});
    }

    const qint64 surplus = m_income - m_expenses;
    if (surplus > 0) {
        branches.append({QStringLiteral("Épargne nette"), surplus,
                         dark ? QColor(QStringLiteral("#E2FA3A")) : QColor(QStringLiteral("#22C55E"))});
    }

    if (branches.isEmpty()) {
        return;
    }

    const qreal topY = 40.0;
    const qreal availH = qMax(110.0, height() - topY - 16.0);
    const qreal srcX = 16.0;
    const qreal srcW = 14.0;
    const qreal rightColW = 248.0;
    const qreal dstX = qMax(srcX + 120.0, width() - rightColW);
    const qreal dstW = 12.0;
    const qreal textX = dstX + dstW + 10.0;
    const qreal textW = qMax(80.0, width() - textX - 10.0);

    // Pilier source gauche
    p.setPen(Qt::NoPen);
    p.setBrush(dark ? QColor(QStringLiteral("#E2FA3A")) : QColor(QStringLiteral("#11130C")));
    p.drawRoundedRect(QRectF(srcX, topY, srcW, availH), 4.0, 4.0);

    QFont lblFont(QStringLiteral("DM Sans"), 9, QFont::DemiBold);

    const qreal gap = 7.0;
    const qreal usableH = qMax(50.0, availH - gap * (branches.size() - 1));
    QVector<qreal> heights(branches.size());
    qreal sumH = 0.0;
    for (int i = 0; i < branches.size(); ++i) {
        const qreal ratio = static_cast<qreal>(branches.at(i).amount) / static_cast<qreal>(totalFlow);
        heights[i] = qMax(18.0, usableH * ratio);
        sumH += heights[i];
    }
    const qreal normScale = (sumH > usableH && sumH > 0.0) ? (usableH / sumH) : 1.0;

    qreal srcCursorY = topY;
    qreal dstCursorY = topY;

    for (int i = 0; i < branches.size(); ++i) {
        const Branch &b = branches.at(i);
        const qreal ratio = static_cast<qreal>(b.amount) / static_cast<qreal>(totalFlow);
        const qreal bandH = heights[i] * normScale;

        const qreal sY0 = srcCursorY;
        const qreal sY1 = qMin(topY + availH, sY0 + availH * ratio);
        const qreal dY0 = dstCursorY;
        const qreal dY1 = dY0 + bandH;

        const qreal x0 = srcX + srcW;
        const qreal x1 = dstX;
        const qreal cx = (x0 + x1) / 2.0;

        QPainterPath ribbon;
        ribbon.moveTo(x0, sY0);
        ribbon.cubicTo(cx, sY0, cx, dY0, x1, dY0);
        ribbon.lineTo(x1, dY1);
        ribbon.cubicTo(cx, dY1, cx, sY1, x0, sY1);
        ribbon.closeSubpath();

        QColor ribbonCol = b.color;
        ribbonCol.setAlpha(dark ? 95 : 85);
        p.setBrush(ribbonCol);
        p.setPen(Qt::NoPen);
        p.drawPath(ribbon);

        p.setBrush(b.color);
        p.drawRoundedRect(QRectF(dstX, dY0, dstW, bandH), 3.0, 3.0);

        const QString pct = QStringLiteral("%1%").arg(qRound(ratio * 100.0));
        const QString valTxt = m_privacy ? QStringLiteral("•••• XOF") : AppInfo::formatAmount(b.amount);

        if (bandH >= 30.0) {
            p.setFont(lblFont);
            p.setPen(ink);
            p.drawText(QRectF(textX, dY0, textW, bandH * 0.54),
                       Qt::AlignLeft | Qt::AlignVCenter,
                       QStringLiteral("%1 (%2)").arg(b.label, pct));

            p.setFont(amtFont);
            p.setPen(muted);
            p.drawText(QRectF(textX, dY0 + bandH * 0.48, textW, bandH * 0.52),
                       Qt::AlignLeft | Qt::AlignVCenter,
                       valTxt);
        } else {
            p.setFont(lblFont);
            p.setPen(ink);
            p.drawText(QRectF(textX, dY0 - 2.0, textW, bandH + 4.0),
                       Qt::AlignLeft | Qt::AlignVCenter,
                       QStringLiteral("%1 (%2) : %3").arg(b.label, pct, valTxt));
        }

        srcCursorY = sY1;
        dstCursorY = dY1 + gap;
    }
}
