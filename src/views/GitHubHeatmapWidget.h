/**
 * @file GitHubHeatmapWidget.h
 * @brief Widget reproduisant fidèlement la heatmap d'activité annuelle style GitHub (53 sem. x 7 j.).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_GITHUBHEATMAPWIDGET_H
#define CASHFLOOD_VIEWS_GITHUBHEATMAPWIDGET_H

#include "models/Enums.h"

#include <QDate>
#include <QMap>
#include <QRectF>
#include <QVector>
#include <QWidget>

class QPushButton;
class QLabel;

/**
 * @brief Graphe matriciel 53x7 exact style GitHub (Lun/Mer/Ven, mois en haut, 5 niveaux verts, légende Moins..Plus).
 */
class GitHubHeatmapWidget : public QWidget
{
    Q_OBJECT

public:
    explicit GitHubHeatmapWidget(QWidget *parent = nullptr);

    void setYearData(int year, const QMap<QDate, qint64> &dailyAmounts);
    void setThemeMode(ThemeMode mode);
    void setPrivacyMode(bool enabled);

    int selectedYear() const;
    QSize minimumSizeHint() const override;

signals:
    void yearChanged(int year);
    void dateClicked(const QDate &date);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    struct CellInfo
    {
        QDate date;
        qint64 amount = 0;
        int level = 0;
        QRectF rect;
    };

    void rebuildGridCells();
    int hitCell(const QPoint &pos) const;

    int m_year = 2026;
    QMap<QDate, qint64> m_amounts;
    qint64 m_maxDaily = 0;
    qint64 m_yearTotal = 0;
    int m_activeDays = 0;
    ThemeMode m_theme = ThemeMode::Light;
    bool m_privacy = false;
    int m_hoveredIdx = -1;
    QVector<CellInfo> m_cells;
    QLabel *m_summaryLabel = nullptr;
    QLabel *m_yearLabel = nullptr;
    QPushButton *m_prevYearBtn = nullptr;
    QPushButton *m_nextYearBtn = nullptr;
    QRectF m_gridArea;
};

#endif // CASHFLOOD_VIEWS_GITHUBHEATMAPWIDGET_H
