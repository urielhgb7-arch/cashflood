/**
 * @file ReportService.h
 * @brief Génération de rapports financiers mensuels au format PDF via QPdfWriter (B6).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_REPORTSERVICE_H
#define CASHFLOOD_SERVICES_REPORTSERVICE_H

#include <QDate>
#include <QObject>
#include <QString>

class BudgetService;
class StatisticsService;

/**
 * @brief Construit un document HTML structuré puis l'exporte en PDF sans dépendance externe.
 */
class ReportService : public QObject
{
    Q_OBJECT

public:
    ReportService(StatisticsService &statisticsService,
                  BudgetService &budgetService,
                  QObject *parent = nullptr);

    bool exportMonthlyPdf(const QDate &month, const QString &path) const;

    /**
     * @brief Génère un rapport financier PDF sur une plage de dates et un compte donnés.
     * @param from Date de début incluse.
     * @param to Date de fin incluse.
     * @param path Chemin du fichier PDF de destination.
     * @param accountId Identifiant du compte à isoler (0 = tous les comptes).
     * @param accountLabel Libellé du compte affiché dans l'en-tête PDF.
     * @return true si le fichier PDF a bien été écrit sur disque.
     */
    bool exportPeriodPdf(const QDate &from,
                         const QDate &to,
                         const QString &path,
                         int accountId = 0,
                         const QString &accountLabel = QString()) const;
    QString lastError() const;

private:
    StatisticsService &m_statisticsService;
    BudgetService &m_budgetService;
    mutable QString m_lastError;
};

#endif // CASHFLOOD_SERVICES_REPORTSERVICE_H
