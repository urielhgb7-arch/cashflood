/**
 * @file BudgetTableModel.h
 * @brief Modèle Qt tabulaire des budgets et de leur état de consommation (F4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_QTMODELS_BUDGETTABLEMODEL_H
#define CASHFLOOD_QTMODELS_BUDGETTABLEMODEL_H

#include "models/Budget.h"
#include "models/BudgetStatus.h"

#include <QAbstractTableModel>
#include <QDate>
#include <QList>

class AppContext;

/**
 * @brief Affiche chaque budget, son plafond, ses dépenses sur la période, son pourcentage et son alerte.
 */
class BudgetTableModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    explicit BudgetTableModel(AppContext &context, QObject *parent = nullptr);

    void setReferenceDate(const QDate &date);
    Budget budgetAt(int row) const;
    BudgetStatus statusAt(int row) const;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

public slots:
    void refresh();

private:
    AppContext &m_context;
    QDate m_refDate = QDate::currentDate();
    QList<BudgetStatus> m_statuses;
};

#endif // CASHFLOOD_QTMODELS_BUDGETTABLEMODEL_H
