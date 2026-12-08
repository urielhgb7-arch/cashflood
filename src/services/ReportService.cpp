/**
 * @file ReportService.cpp
 * @brief Implémentation de l'export de rapport mensuel PDF avec QPdfWriter + QTextDocument (B6).
 * @author Groupe 08
 */

#include "services/ReportService.h"

#include "services/BudgetService.h"
#include "services/StatisticsService.h"
#include "utils/AppInfo.h"

#include <QFileInfo>
#include <QPageSize>
#include <QPdfWriter>
#include <QTextDocument>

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
    m_lastError.clear();
    if (path.trimmed().isEmpty()) {
        m_lastError = QStringLiteral("Le chemin de destination du PDF est vide.");
        return false;
    }

    const QDate refMonth = month.isValid() ? QDate(month.year(), month.month(), 1)
                                           : QDate(QDate::currentDate().year(), QDate::currentDate().month(), 1);
    const MonthlySummary summary = m_statisticsService.monthlySummary(refMonth);
    const QList<BudgetStatus> budgets = m_budgetService.allStatuses(refMonth);

    // Construction d'un HTML sobre et lisible pour rendu vectoriel dans QPdfWriter
    QString html;
    html += QStringLiteral(
                "<html><head><style>"
                "body { font-family: sans-serif; color: #0F172A; font-size: 11pt; }"
                "h1 { color: #0369A1; margin-bottom: 4px; }"
                "h2 { color: #1E293B; border-bottom: 1px solid #CBD5E1; padding-bottom: 4px; margin-top: 18px; }"
                "table { width: 100%; border-collapse: collapse; margin-top: 8px; }"
                "th, td { border: 1px solid #CBD5E1; padding: 6px 8px; text-align: left; }"
                "th { background-color: #F1F5F9; }"
                ".num { text-align: right; }"
                ".warn { color: #B91C1C; font-weight: bold; }"
                "</style></head><body>");

    html += QStringLiteral("<h1>%1 - Rapport mensuel (%2)</h1>")
                .arg(AppInfo::displayName(), refMonth.toString(QStringLiteral("MM/yyyy")));
    html += QStringLiteral("<p>Généré le %1</p>")
                .arg(QDate::currentDate().toString(QStringLiteral("dd/MM/yyyy")));

    html += QStringLiteral(
                "<h2>Synthèse du mois</h2>"
                "<table><tr><th>Indicateur</th><th class='num'>Montant</th></tr>"
                "<tr><td>Revenus</td><td class='num'>%1</td></tr>"
                "<tr><td>Dépenses</td><td class='num'>%2</td></tr>"
                "<tr><td><b>Solde net</b></td><td class='num'><b>%3</b></td></tr></table>")
                .arg(AppInfo::formatAmount(summary.income),
                     AppInfo::formatAmount(summary.expenses),
                     AppInfo::formatAmount(summary.net));

    html += QStringLiteral("<h2>Dépenses par catégorie</h2>");
    if (summary.topExpenses.isEmpty()) {
        html += QStringLiteral("<p>Aucune dépense enregistrée pour ce mois.</p>");
    } else {
        html += QStringLiteral("<table><tr><th>Catégorie</th><th class='num'>Total</th></tr>");
        for (const CategoryTotal &cat : summary.topExpenses) {
            html += QStringLiteral("<tr><td>%1</td><td class='num'>%2</td></tr>")
                        .arg(cat.categoryName.toHtmlEscaped(), AppInfo::formatAmount(cat.total));
        }
        html += QStringLiteral("</table>");
    }

    html += QStringLiteral("<h2>Suivi des budgets</h2>");
    if (budgets.isEmpty()) {
        html += QStringLiteral("<p>Aucun budget configuré.</p>");
    } else {
        html += QStringLiteral(
            "<table><tr><th>Budget</th><th class='num'>Dépensé</th><th class='num'>Plafond</th>"
            "<th class='num'>Utilisation</th><th>État</th></tr>");
        for (const BudgetStatus &st : budgets) {
            const QString stateCell = st.overLimit
                                          ? QStringLiteral("<span class='warn'>Dépassé</span>")
                                          : QStringLiteral("OK");
            html += QStringLiteral(
                        "<tr><td>%1</td><td class='num'>%2</td><td class='num'>%3</td>"
                        "<td class='num'>%4 %</td><td>%5</td></tr>")
                        .arg(st.budget.name.toHtmlEscaped(),
                             AppInfo::formatAmount(st.spent),
                             AppInfo::formatAmount(st.budget.limitAmount),
                             QString::number(st.percentUsed * 100.0, 'f', 1),
                             stateCell);
        }
        html += QStringLiteral("</table>");
    }

    html += QStringLiteral("</body></html>");

    QPdfWriter writer(path);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setTitle(QStringLiteral("%1 - Rapport %2")
                        .arg(AppInfo::displayName(), refMonth.toString(QStringLiteral("yyyy-MM"))));
    writer.setCreator(AppInfo::displayName());

    QTextDocument doc;
    doc.setHtml(html);
    doc.print(&writer);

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
