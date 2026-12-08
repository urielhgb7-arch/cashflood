/**
 * @file ReportService.cpp
 * @brief Implémentation du rapport mensuel PDF vectoriel (Logo F, Volt Chartreuse & Basalte) via QPdfWriter + QPainter (B6).
 * @author Groupe 08
 */

#include "services/ReportService.h"

#include "services/BudgetService.h"
#include "services/StatisticsService.h"
#include "utils/AppInfo.h"

#include <QFileInfo>
#include <QFont>
#include <QFontDatabase>
#include <QFontMetricsF>
#include <QLocale>
#include <QPageLayout>
#include <QPageSize>
#include <QPainter>
#include <QPainterPath>
#include <QPdfWriter>

namespace {

constexpr qreal kPageW = 794.0;
constexpr qreal kMargin = 42.0;

/**
 * @brief Charge une seule fois les polices embarquées dans resources.qrc pour le moteur PDF.
 */
void ensurePdfFontsLoaded()
{
    static bool s_loaded = false;
    if (s_loaded) {
        return;
    }
    s_loaded = true;
    AppInfo::ensureResourcesLoaded();

    const QStringList fontPaths = {
        QStringLiteral(":/fonts/Outfit-Regular.ttf"),
        QStringLiteral(":/fonts/Outfit-SemiBold.ttf"),
        QStringLiteral(":/fonts/Outfit-Bold.ttf"),
        QStringLiteral(":/fonts/DMSans-Regular.ttf"),
        QStringLiteral(":/fonts/DMSans-Medium.ttf"),
        QStringLiteral(":/fonts/DMSans-Bold.ttf"),
        QStringLiteral(":/fonts/IBMPlexMono-Medium.ttf"),
        QStringLiteral(":/fonts/IBMPlexMono-Bold.ttf")
    };
    for (const QString &path : fontPaths) {
        QFontDatabase::addApplicationFont(path);
    }
}

/**
 * @brief Crée une police PDF avec repli système explicite sans-serif ou monospace.
 */
QFont pdfFont(const QString &family, int pixelSize, bool bold = false, bool mono = false)
{
    QFont f(family);
    f.setStyleHint(mono ? QFont::Monospace : QFont::SansSerif);
    f.setPixelSize(pixelSize);
    f.setBold(bold);
    return f;
}

/**
 * @brief Contexte de pagination et coordonnées logiques A4 pour le rendu PDF vectoriel.
 */
struct PdfCanvas
{
    QPdfWriter &writer;
    QPainter &painter;
    qreal pageH = 1123.0;
    qreal y = kMargin;
    int pageNum = 1;

    qreal contentW() const
    {
        return kPageW - (kMargin * 2.0);
    }

    void drawFooter()
    {
        const qreal lineY = pageH - 46.0;
        painter.save();
        painter.setPen(QPen(QColor(QStringLiteral("#DCDED3")), 1.0));
        painter.drawLine(QPointF(kMargin, lineY), QPointF(kPageW - kMargin, lineY));

        painter.setFont(pdfFont(QStringLiteral("DM Sans"), 10));
        painter.setPen(QColor(QStringLiteral("#646958")));
        painter.drawText(QRectF(kMargin, lineY + 8.0, 320.0, 18.0),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         QStringLiteral("%1 - Gestion financière personnelle").arg(AppInfo::displayName()));
        painter.drawText(QRectF(kPageW - kMargin - 300.0, lineY + 8.0, 300.0, 18.0),
                         Qt::AlignRight | Qt::AlignVCenter,
                         QStringLiteral("Document confidentiel SQLite | Page %1").arg(pageNum));
        painter.restore();
    }

    void ensureSpace(qreal needed)
    {
        if (y + needed <= pageH - 64.0) {
            return;
        }
        drawFooter();
        writer.newPage();
        ++pageNum;
        y = kMargin;
    }
};

/**
 * @brief Dessine le Logo F (Double Cascade) en vectoriel dans la zone spécifiée.
 */
void drawDoubleCascadeLogo(QPainter &p, const QRectF &box)
{
    p.save();
    p.setBrush(QColor(QStringLiteral("#181C0E")));
    p.setPen(QPen(QColor(QStringLiteral("#D4F026")), 1.6));
    p.drawRoundedRect(box, 12.0, 12.0);

    const qreal sx = box.width() / 40.0;
    const qreal sy = box.height() / 40.0;
    p.translate(box.left(), box.top());
    p.scale(sx, sy);

    QPen pen(QColor(QStringLiteral("#D4F026")), 3.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    QPainterPath topWave;
    topWave.moveTo(9.0, 17.0);
    topWave.cubicTo(13.0, 10.5, 19.0, 10.5, 22.0, 17.0);
    topWave.cubicTo(25.0, 23.5, 28.0, 19.5, 31.0, 15.0);
    p.drawPath(topWave);

    pen.setColor(QColor(QStringLiteral("#E2FA3A")));
    pen.setWidthF(2.6);
    p.setPen(pen);

    QPainterPath botWave;
    botWave.moveTo(9.0, 25.5);
    botWave.cubicTo(13.0, 19.0, 19.0, 19.0, 22.0, 25.5);
    botWave.cubicTo(25.0, 32.0, 28.0, 27.5, 31.0, 23.5);
    p.drawPath(botWave);
    p.restore();
}

/**
 * @brief Indique si la plage [from, to] correspond exactement à un mois calendaire complet.
 */
bool isWholeCalendarMonth(const QDate &from, const QDate &to)
{
    return from.isValid() && to.isValid()
           && from.day() == 1
           && from.year() == to.year()
           && from.month() == to.month()
           && to.day() == to.daysInMonth();
}

/**
 * @brief Dessine l'en-tête exécutif basalte sombre avec Logo F, plage et compte.
 */
void drawExecutiveHeader(PdfCanvas &c, const QDate &from, const QDate &to, const QString &accountLabel)
{
    QPainter &p = c.painter;
    const QRectF banner(kMargin, c.y, c.contentW(), 92.0);
    const bool fullMonth = isWholeCalendarMonth(from, to);

    p.save();
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(QStringLiteral("#11130C")));
    p.drawRoundedRect(banner, 14.0, 14.0);

    drawDoubleCascadeLogo(p, QRectF(banner.left() + 20.0, banner.top() + 23.0, 46.0, 46.0));

    QFont tagFont = pdfFont(QStringLiteral("DM Sans"), 10, true);
    tagFont.setLetterSpacing(QFont::AbsoluteSpacing, 1.4);
    p.setFont(tagFont);
    p.setPen(QColor(QStringLiteral("#D4F026")));
    p.drawText(QRectF(banner.left() + 80.0, banner.top() + 22.0, 320.0, 16.0),
               Qt::AlignLeft | Qt::AlignVCenter,
               fullMonth ? QStringLiteral("RAPPORT FINANCIER MENSUEL")
                         : QStringLiteral("RAPPORT FINANCIER SUR PÉRIODE"));

    p.setFont(pdfFont(QStringLiteral("Outfit"), 23, true));
    p.setPen(QColor(QStringLiteral("#FFFFFF")));
    p.drawText(QRectF(banner.left() + 80.0, banner.top() + 41.0, 320.0, 30.0),
               Qt::AlignLeft | Qt::AlignVCenter,
               AppInfo::displayName());

    QString periodText;
    if (fullMonth) {
        const QLocale fr(QLocale::French);
        periodText = fr.toString(from, QStringLiteral("MMMM yyyy"));
        if (!periodText.isEmpty()) {
            periodText[0] = periodText.at(0).toUpper();
        }
    } else {
        periodText = QStringLiteral("%1 -> %2")
                         .arg(from.toString(QStringLiteral("dd/MM/yyyy")),
                              to.toString(QStringLiteral("dd/MM/yyyy")));
    }

    const QString scopeName = accountLabel.trimmed().isEmpty()
                                  ? QStringLiteral("Tous les comptes")
                                  : accountLabel.trimmed();

    p.setFont(pdfFont(QStringLiteral("IBM Plex Mono"), 10, false, true));
    p.setPen(QColor(QStringLiteral("#E2E6D7")));
    p.drawText(QRectF(banner.right() - 290.0, banner.top() + 17.0, 270.0, 18.0),
               Qt::AlignRight | Qt::AlignVCenter,
               QStringLiteral("Période : %1").arg(periodText));
    p.setPen(QColor(QStringLiteral("#D4F026")));
    p.drawText(QRectF(banner.right() - 290.0, banner.top() + 37.0, 270.0, 18.0),
               Qt::AlignRight | Qt::AlignVCenter,
               QStringLiteral("Compte : %1").arg(scopeName));
    p.setPen(QColor(QStringLiteral("#B9C0AC")));
    p.drawText(QRectF(banner.right() - 290.0, banner.top() + 57.0, 270.0, 18.0),
               Qt::AlignRight | Qt::AlignVCenter,
               QStringLiteral("Édité le : %1").arg(QDate::currentDate().toString(QStringLiteral("dd/MM/yyyy"))));
    p.restore();

    c.y = banner.bottom() + 20.0;
}

/**
 * @brief Dessine la rangée de 3 cartes KPI (Revenus, Dépenses et Solde net dégagé).
 */
void drawKpiRow(PdfCanvas &c, const MonthlySummary &summary)
{
    QPainter &p = c.painter;
    const qreal gap = 14.0;
    const qreal cardW = (c.contentW() - (gap * 2.0)) / 3.0;
    const qreal cardH = 74.0;

    /** @brief Définition visuelle d'une carte KPI. */
    struct KpiCard { QString label; QString value; QColor bg; QColor border; QColor accent; QColor lblCol; QColor valCol; };
    const QString signNet = (summary.net >= 0) ? QStringLiteral("+") : QString();
    const QList<KpiCard> cards = {
        {QStringLiteral("REVENUS DU MOIS"),
         QStringLiteral("+%1").arg(AppInfo::formatAmount(summary.income)),
         QColor(QStringLiteral("#FAFBF6")), QColor(QStringLiteral("#DCDED3")),
         QColor(QStringLiteral("#15803D")), QColor(QStringLiteral("#646958")), QColor(QStringLiteral("#15803D"))},
        {QStringLiteral("DÉPENSES DU MOIS"),
         QStringLiteral("-%1").arg(AppInfo::formatAmount(summary.expenses)),
         QColor(QStringLiteral("#FAFBF6")), QColor(QStringLiteral("#DCDED3")),
         QColor(QStringLiteral("#B91C1C")), QColor(QStringLiteral("#646958")), QColor(QStringLiteral("#B91C1C"))},
        {QStringLiteral("SOLDE NET DÉGAGÉ"),
         QStringLiteral("%1%2").arg(signNet, AppInfo::formatAmount(summary.net)),
         QColor(QStringLiteral("#11130C")), QColor(QStringLiteral("#11130C")),
         QColor(QStringLiteral("#D4F026")), QColor(QStringLiteral("#D4F026")),
         (summary.net >= 0) ? QColor(QStringLiteral("#D4F026")) : QColor(QStringLiteral("#F87171"))}
    };

    p.save();
    for (int i = 0; i < cards.size(); ++i) {
        const KpiCard &k = cards.at(i);
        const QRectF r(kMargin + (i * (cardW + gap)), c.y, cardW, cardH);

        p.setBrush(k.bg);
        p.setPen(QPen(k.border, 1.0));
        p.drawRoundedRect(r, 10.0, 10.0);

        QPainterPath clip;
        clip.addRoundedRect(r, 10.0, 10.0);
        p.save();
        p.setClipPath(clip);
        p.setPen(Qt::NoPen);
        p.setBrush(k.accent);
        p.drawRect(QRectF(r.left(), r.top(), r.width(), 4.5));
        p.restore();

        QFont lf = pdfFont(QStringLiteral("DM Sans"), 10, true);
        lf.setLetterSpacing(QFont::AbsoluteSpacing, 0.8);
        p.setFont(lf);
        p.setPen(k.lblCol);
        p.drawText(QRectF(r.left() + 14.0, r.top() + 14.0, r.width() - 28.0, 16.0),
                   Qt::AlignLeft | Qt::AlignVCenter, k.label);

        p.setFont(pdfFont(QStringLiteral("IBM Plex Mono"), 17, true, true));
        p.setPen(k.valCol);
        p.drawText(QRectF(r.left() + 14.0, r.top() + 34.0, r.width() - 28.0, 28.0),
                   Qt::AlignLeft | Qt::AlignVCenter, k.value);
    }
    p.restore();

    c.y += cardH + 22.0;
}

/**
 * @brief Dessine un titre de section souligné d'une barre verticale Volt Chartreuse.
 */
void drawSectionTitle(PdfCanvas &c, const QString &title)
{
    c.ensureSpace(46.0);
    QPainter &p = c.painter;
    p.save();
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(QStringLiteral("#D4F026")));
    p.drawRoundedRect(QRectF(kMargin, c.y + 1.0, 4.5, 16.0), 2.0, 2.0);

    QFont tf = pdfFont(QStringLiteral("Outfit"), 13, true);
    tf.setLetterSpacing(QFont::AbsoluteSpacing, 0.7);
    p.setFont(tf);
    p.setPen(QColor(QStringLiteral("#11130C")));
    p.drawText(QRectF(kMargin + 12.0, c.y - 1.0, c.contentW() - 12.0, 20.0),
               Qt::AlignLeft | Qt::AlignVCenter, title);
    p.restore();
    c.y += 26.0;
}

/**
 * @brief Dessine le bandeau d'en-tête sombre arrondi d'un tableau.
 */
void drawDarkTableHeader(QPainter &p, const QRectF &bar, const QList<QPair<QRectF, int>> &cols, const QStringList &titles)
{
    p.save();
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(QStringLiteral("#11130C")));
    p.drawRoundedRect(bar, 8.0, 8.0);

    QFont hf = pdfFont(QStringLiteral("DM Sans"), 10, true);
    hf.setLetterSpacing(QFont::AbsoluteSpacing, 0.8);
    p.setFont(hf);
    p.setPen(QColor(QStringLiteral("#D4F026")));

    for (int i = 0; i < cols.size(); ++i) {
        p.drawText(cols.at(i).first, cols.at(i).second | Qt::AlignVCenter, titles.at(i));
    }
    p.restore();
}

/**
 * @brief Dessine le tableau de répartition des dépenses par catégorie avec pastilles couleur.
 */
void drawCategoryTable(PdfCanvas &c, const MonthlySummary &summary)
{
    drawSectionTitle(c, QStringLiteral("RÉPARTITION DES DÉPENSES PAR CATÉGORIE"));
    QPainter &p = c.painter;

    if (summary.topExpenses.isEmpty()) {
        QFont mf(QStringLiteral("DM Sans"));
        mf.setPixelSize(11);
        p.save();
        p.setFont(mf);
        p.setPen(QColor(QStringLiteral("#646958")));
        p.drawText(QRectF(kMargin, c.y, c.contentW(), 24.0), Qt::AlignLeft | Qt::AlignVCenter,
                   QStringLiteral("Aucune dépense enregistrée pour cette période."));
        p.restore();
        c.y += 32.0;
        return;
    }

    const qreal w = c.contentW();
    const qreal col1W = w * 0.54;
    const qreal col2W = w * 0.16;
    const qreal col3W = w - col1W - col2W;

    auto headerCols = [&]() {
        const QRectF hdr(kMargin, c.y, w, 30.0);
        const QList<QPair<QRectF, int>> cols = {
            {QRectF(hdr.left() + 14.0, hdr.top(), col1W - 14.0, hdr.height()), Qt::AlignLeft},
            {QRectF(hdr.left() + col1W, hdr.top(), col2W, hdr.height()), Qt::AlignRight},
            {QRectF(hdr.left() + col1W + col2W, hdr.top(), col3W - 14.0, hdr.height()), Qt::AlignRight}
        };
        drawDarkTableHeader(p, hdr, cols, {QStringLiteral("CATÉGORIE"), QStringLiteral("PART"), QStringLiteral("MONTANT")});
        c.y += 32.0;
    };

    c.ensureSpace(66.0);
    headerCols();

    qreal totalExp = 0.0;
    for (const CategoryTotal &cat : summary.topExpenses) {
        totalExp += static_cast<qreal>(qMax<qint64>(0, cat.total));
    }

    const QFont rowFont = pdfFont(QStringLiteral("DM Sans"), 11);
    QFont monoFont = pdfFont(QStringLiteral("IBM Plex Mono"), 11, false, true);

    for (int i = 0; i < summary.topExpenses.size(); ++i) {
        const qreal beforeY = c.y;
        c.ensureSpace(32.0);
        if (c.y < beforeY) {
            headerCols();
        }

        const CategoryTotal &cat = summary.topExpenses.at(i);
        const QRectF row(kMargin, c.y, w, 30.0);
        p.save();
        p.setPen(Qt::NoPen);
        p.setBrush((i % 2 == 1) ? QColor(QStringLiteral("#FAFAF7")) : QColor(QStringLiteral("#FFFFFF")));
        p.drawRect(row);
        p.setPen(QPen(QColor(QStringLiteral("#ECEEE4")), 0.8));
        p.drawLine(QPointF(row.left(), row.bottom()), QPointF(row.right(), row.bottom()));

        QColor dotCol(cat.color);
        if (!dotCol.isValid()) {
            dotCol = QColor(QStringLiteral("#64748B"));
        }
        p.setPen(Qt::NoPen);
        p.setBrush(dotCol);
        p.drawEllipse(QPointF(row.left() + 18.0, row.center().y()), 4.5, 4.5);

        p.setFont(rowFont);
        p.setPen(QColor(QStringLiteral("#1C1F14")));
        p.drawText(QRectF(row.left() + 30.0, row.top(), col1W - 36.0, row.height()),
                   Qt::AlignLeft | Qt::AlignVCenter, cat.categoryName);

        const qreal pct = (totalExp > 0.0) ? (cat.total * 100.0 / totalExp) : 0.0;
        p.setFont(monoFont);
        p.setPen(QColor(QStringLiteral("#4B5140")));
        p.drawText(QRectF(row.left() + col1W, row.top(), col2W, row.height()),
                   Qt::AlignRight | Qt::AlignVCenter,
                   QStringLiteral("%1 %").arg(QString::number(pct, 'f', 1)));

        monoFont.setBold(true);
        p.setFont(monoFont);
        p.setPen(QColor(QStringLiteral("#11130C")));
        p.drawText(QRectF(row.left() + col1W + col2W, row.top(), col3W - 14.0, row.height()),
                   Qt::AlignRight | Qt::AlignVCenter, AppInfo::formatAmount(cat.total));
        monoFont.setBold(false);
        p.restore();

        c.y += 30.0;
    }
    c.y += 22.0;
}

/**
 * @brief Dessine le tableau de suivi des budgets avec barres de progression et badges verts/ambres/rouges.
 */
void drawBudgetTable(PdfCanvas &c, const QList<BudgetStatus> &budgets)
{
    drawSectionTitle(c, QStringLiteral("SUIVI DES BUDGETS & PLAFONDS"));
    QPainter &p = c.painter;

    if (budgets.isEmpty()) {
        QFont mf(QStringLiteral("DM Sans"));
        mf.setPixelSize(11);
        p.save();
        p.setFont(mf);
        p.setPen(QColor(QStringLiteral("#646958")));
        p.drawText(QRectF(kMargin, c.y, c.contentW(), 24.0), Qt::AlignLeft | Qt::AlignVCenter,
                   QStringLiteral("Aucun budget configuré."));
        p.restore();
        c.y += 32.0;
        return;
    }

    const qreal w = c.contentW();
    const qreal c1 = w * 0.28;
    const qreal c2 = w * 0.16;
    const qreal c3 = w * 0.16;
    const qreal c4 = w * 0.23;
    const qreal c5 = w - c1 - c2 - c3 - c4;

    auto headerCols = [&]() {
        const QRectF hdr(kMargin, c.y, w, 30.0);
        const QList<QPair<QRectF, int>> cols = {
            {QRectF(hdr.left() + 14.0, hdr.top(), c1 - 14.0, hdr.height()), Qt::AlignLeft},
            {QRectF(hdr.left() + c1, hdr.top(), c2, hdr.height()), Qt::AlignRight},
            {QRectF(hdr.left() + c1 + c2, hdr.top(), c3, hdr.height()), Qt::AlignRight},
            {QRectF(hdr.left() + c1 + c2 + c3 + 14.0, hdr.top(), c4 - 14.0, hdr.height()), Qt::AlignLeft},
            {QRectF(hdr.left() + c1 + c2 + c3 + c4, hdr.top(), c5 - 12.0, hdr.height()), Qt::AlignCenter}
        };
        drawDarkTableHeader(p, hdr, cols,
                            {QStringLiteral("BUDGET"), QStringLiteral("DÉPENSÉ"), QStringLiteral("PLAFOND"),
                             QStringLiteral("PROGRESSION"), QStringLiteral("STATUT")});
        c.y += 32.0;
    };

    c.ensureSpace(68.0);
    headerCols();

    const QFont nameFont = pdfFont(QStringLiteral("DM Sans"), 11, true);
    const QFont monoFont = pdfFont(QStringLiteral("IBM Plex Mono"), 10, false, true);
    const QFont pillFont = pdfFont(QStringLiteral("DM Sans"), 9, true);

    for (int i = 0; i < budgets.size(); ++i) {
        const qreal beforeY = c.y;
        c.ensureSpace(34.0);
        if (c.y < beforeY) {
            headerCols();
        }

        const BudgetStatus &st = budgets.at(i);
        const QRectF row(kMargin, c.y, w, 34.0);
        p.save();
        p.setPen(Qt::NoPen);
        p.setBrush((i % 2 == 1) ? QColor(QStringLiteral("#FAFAF7")) : QColor(QStringLiteral("#FFFFFF")));
        p.drawRect(row);
        p.setPen(QPen(QColor(QStringLiteral("#ECEEE4")), 0.8));
        p.drawLine(QPointF(row.left(), row.bottom()), QPointF(row.right(), row.bottom()));

        p.setFont(nameFont);
        p.setPen(QColor(QStringLiteral("#11130C")));
        p.drawText(QRectF(row.left() + 14.0, row.top(), c1 - 18.0, row.height()),
                   Qt::AlignLeft | Qt::AlignVCenter, st.budget.name);

        p.setFont(monoFont);
        p.setPen(QColor(QStringLiteral("#1C1F14")));
        p.drawText(QRectF(row.left() + c1, row.top(), c2, row.height()),
                   Qt::AlignRight | Qt::AlignVCenter, AppInfo::formatAmount(st.spent));
        p.setPen(QColor(QStringLiteral("#646958")));
        p.drawText(QRectF(row.left() + c1 + c2, row.top(), c3, row.height()),
                   Qt::AlignRight | Qt::AlignVCenter, AppInfo::formatAmount(st.budget.limitAmount));

        const double pct = st.percentUsed * 100.0;
        const bool isWarn = (!st.overLimit && pct >= 85.0);
        const QColor barCol = st.overLimit
                                  ? QColor(QStringLiteral("#DC2626"))
                                  : (isWarn ? QColor(QStringLiteral("#D97706")) : QColor(QStringLiteral("#15803D")));

        const QRectF track(row.left() + c1 + c2 + c3 + 14.0, row.center().y() - 3.5, 66.0, 7.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(QStringLiteral("#E5E7DD")));
        p.drawRoundedRect(track, 3.5, 3.5);
        const qreal fillW = qBound(0.0, pct / 100.0, 1.0) * track.width();
        if (fillW > 0.5) {
            p.setBrush(barCol);
            p.drawRoundedRect(QRectF(track.left(), track.top(), fillW, track.height()), 3.5, 3.5);
        }

        p.setFont(monoFont);
        p.setPen(QColor(QStringLiteral("#11130C")));
        p.drawText(QRectF(track.right() + 6.0, row.top(), 42.0, row.height()),
                   Qt::AlignRight | Qt::AlignVCenter,
                   QStringLiteral("%1 %").arg(QString::number(pct, 'f', 0)));

        const QString pillTxt = st.overLimit
                                    ? QStringLiteral("Dépassé")
                                    : (isWarn ? QStringLiteral("Proche") : QStringLiteral("Dans le budget"));
        const QColor pillBg = st.overLimit
                                  ? QColor(QStringLiteral("#FEE2E2"))
                                  : (isWarn ? QColor(QStringLiteral("#FEF3C7")) : QColor(QStringLiteral("#DCFCE7")));
        const QColor pillFg = st.overLimit
                                  ? QColor(QStringLiteral("#991B1B"))
                                  : (isWarn ? QColor(QStringLiteral("#92400E")) : QColor(QStringLiteral("#166534")));

        const QFontMetricsF fm(pillFont);
        const qreal pillW = qMin(c5 - 12.0, fm.horizontalAdvance(pillTxt) + 18.0);
        const QRectF pillRect(row.left() + c1 + c2 + c3 + c4 + ((c5 - 12.0 - pillW) / 2.0),
                              row.center().y() - 10.0, pillW, 20.0);
        p.setPen(Qt::NoPen);
        p.setBrush(pillBg);
        p.drawRoundedRect(pillRect, 9.0, 9.0);
        p.setFont(pillFont);
        p.setPen(pillFg);
        p.drawText(pillRect, Qt::AlignCenter, pillTxt);
        p.restore();

        c.y += 34.0;
    }
}

} // namespace

ReportService::ReportService(StatisticsService &statisticsService,
                             BudgetService &budgetService,
                             QObject *parent)
    : QObject(parent)
    , m_statisticsService(statisticsService)
    , m_budgetService(budgetService)
{
}

bool ReportService::exportMonthlyPdf(const QDate &month, const QString &path) const
{
    const QDate refMonth = month.isValid()
                               ? QDate(month.year(), month.month(), 1)
                               : QDate(QDate::currentDate().year(), QDate::currentDate().month(), 1);
    const QDate endMonth(refMonth.year(), refMonth.month(), refMonth.daysInMonth());
    return exportPeriodPdf(refMonth, endMonth, path, 0, QString());
}

bool ReportService::exportPeriodPdf(const QDate &from,
                                    const QDate &to,
                                    const QString &path,
                                    int accountId,
                                    const QString &accountLabel) const
{
    m_lastError.clear();
    if (path.trimmed().isEmpty()) {
        m_lastError = QStringLiteral("Le chemin de destination du PDF est vide.");
        return false;
    }

    const QDate startDate = from.isValid()
                                ? from
                                : QDate(QDate::currentDate().year(), QDate::currentDate().month(), 1);
    const QDate endDate = to.isValid() ? to : startDate;
    if (startDate > endDate) {
        m_lastError = QStringLiteral("La date de début doit être antérieure ou égale à la date de fin.");
        return false;
    }

    ensurePdfFontsLoaded();
    const MonthlySummary summary = m_statisticsService.periodSummary(startDate, endDate, accountId);
    const QList<BudgetStatus> budgets = m_budgetService.allStatuses(endDate);

    QPdfWriter writer(path);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setPageMargins(QMarginsF(0, 0, 0, 0), QPageLayout::Millimeter);
    writer.setResolution(150);
    writer.setTitle(QStringLiteral("%1 - Rapport %2_%3")
                        .arg(AppInfo::displayName(),
                             startDate.toString(QStringLiteral("yyyy-MM-dd")),
                             endDate.toString(QStringLiteral("yyyy-MM-dd"))));
    writer.setCreator(AppInfo::displayName());

    QPainter painter;
    if (!painter.begin(&writer)) {
        m_lastError = QStringLiteral("Impossible d'ouvrir le fichier PDF en écriture (%1).").arg(path);
        return false;
    }
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    const QRectF devRect = painter.viewport();
    const qreal scale = devRect.width() / kPageW;
    painter.scale(scale, scale);

    PdfCanvas canvas{writer, painter, devRect.height() / scale, kMargin, 1};
    drawExecutiveHeader(canvas, startDate, endDate, accountLabel);
    drawKpiRow(canvas, summary);
    drawCategoryTable(canvas, summary);
    drawBudgetTable(canvas, budgets);
    canvas.drawFooter();
    painter.end();

    const QFileInfo info(path);
    if (!info.exists() || info.size() == 0) {
        m_lastError = QStringLiteral("La génération du fichier PDF a échoué (%1).").arg(path);
        return false;
    }

    return true;
}

QString ReportService::lastError() const
{
    return m_lastError;
}
