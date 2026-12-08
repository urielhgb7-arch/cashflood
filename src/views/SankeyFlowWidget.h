/**
 * @file SankeyFlowWidget.h
 * @brief Diagramme de flux financiers type Sankey (Revenus -> Catégories & Épargne).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_SANKEYFLOWWIDGET_H
#define CASHFLOOD_VIEWS_SANKEYFLOWWIDGET_H

#include "models/CategoryTotal.h"
#include "models/Enums.h"

#include <QList>
#include <QWidget>

/**
 * @brief Représente visuellement le partage des revenus mensuels en flux proportionnels.
 */
class SankeyFlowWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SankeyFlowWidget(QWidget *parent = nullptr);

    void setFlowData(qint64 totalIncome,
                     const QList<CategoryTotal> &topExpenses,
                     qint64 totalExpenses);
    void setThemeMode(ThemeMode mode);
    void setPrivacyMode(bool enabled);

    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    qint64 m_income = 0;
    qint64 m_expenses = 0;
    QList<CategoryTotal> m_topExpenses;
    ThemeMode m_theme = ThemeMode::Light;
    bool m_privacy = false;
};

#endif // CASHFLOOD_VIEWS_SANKEYFLOWWIDGET_H
