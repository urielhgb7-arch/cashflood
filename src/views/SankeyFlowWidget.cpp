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
    p.drawText(QRectF(10, 6, width() - 20, 24), Qt::AlignLeft | Qt::AlignVCenter,
               QStringLiteral("Flux des revenus (Sankey)"));

    const qint64 totalFlow = qMax(m_income, m_expenses);
    if (totalFlow <= 0) {
        QFont body(QStringLiteral("DM Sans"), 10);
        p.setFont(body);
        p.setPen(muted);
        p.drawText(rect(), Qt::AlignCenter, QStringLiteral("Ajoutez des revenus et dépenses ce mois pour afficher le flux."));
        return;
    }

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
    const qreal availH = qMax(90.0, height() - topY - 16.0);
    const qreal srcX = 16.0;
    const qreal srcW = 14.0;
    const qreal dstX = width() - 180.0;
    const qreal dstW = 12.0;

    // Pilier source gauche
    p.setPen(Qt::NoPen);
    p.setBrush(dark ? QColor(QStringLiteral("#E2FA3A")) : QColor(QStringLiteral("#11130C")));
    p.drawRoundedRect(QRectF(srcX, topY, srcW, availH), 4.0, 4.0);

    QFont lblFont(QStringLiteral("DM Sans"), 9, QFont::DemiBold);
    QFont amtFont(QStringLiteral("IBM Plex Mono"), 9, QFont::Bold);

    const qreal gap = 8.0;
    const qreal usableH = qMax(40.0, availH - gap * (branches.size() - 1));

    qreal srcCursorY = topY;
    qreal dstCursorY = topY;

    for (const Branch &b : branches) {
        const qreal ratio = static_cast<qreal>(b.amount) / static_cast<qreal>(totalFlow);
        const qreal bandH = qMax(12.0, usableH * ratio);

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

        p.setFont(lblFont);
        p.setPen(ink);
        p.drawText(QRectF(dstX + dstW + 8.0, dY0 - 2.0, 154.0, bandH / 2.0 + 6.0),
                   Qt::AlignLeft | Qt::AlignVCenter,
                   QStringLiteral("%1 (%2)").arg(b.label, pct));

        p.setFont(amtFont);
        p.setPen(muted);
        p.drawText(QRectF(dstX + dstW + 8.0, dY0 + bandH / 2.0 - 2.0, 154.0, bandH / 2.0 + 4.0),
                   Qt::AlignLeft | Qt::AlignVCenter,
                   valTxt);

        srcCursorY = sY1;
        dstCursorY = dY1 + gap;
    }

    // Resume source a gauche au-dessus/bas
    p.setFont(amtFont);
    p.setPen(ink);
    p.drawText(QRectF(srcX + 22.0, topY, 150.0, 22.0), Qt::AlignLeft | Qt::AlignVCenter,
               m_privacy ? QStringLiteral("Entrées : ••••") : QStringLiteral("Entrées : %1").arg(AppInfo::formatAmount(totalFlow)));
}
