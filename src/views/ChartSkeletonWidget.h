/**
 * @file ChartSkeletonWidget.h
 * @brief Widget de chargement squelette (shimmer animé) pendant la reconstruction d'un graphique boursier.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_CHARTSKELETONWIDGET_H
#define CASHFLOOD_VIEWS_CHARTSKELETONWIDGET_H

#include <QHideEvent>
#include <QPaintEvent>
#include <QShowEvent>
#include <QString>
#include <QTimer>
#include <QWidget>

/**
 * @brief Affiche un squelette de chandeliers et d'axes avec balayage lumineux pendant le chargement réseau.
 */
class ChartSkeletonWidget : public QWidget
{
    Q_OBJECT

public:
    /**
     * @brief Construit le widget squelette pour la zone graphique.
     * @param parent Widget parent éventuel.
     */
    explicit ChartSkeletonWidget(QWidget *parent = nullptr);

    /**
     * @brief Adapte les teintes du squelette au thème clair ou sombre.
     * @param dark true pour le thème sombre, false pour le thème clair.
     */
    void setDarkMode(bool dark);

    /**
     * @brief Définit le libellé affiché dans la pilule centrale de chargement.
     * @param symbol Symbole en cours de chargement (optionnel).
     */
    void setLoadingSymbol(const QString &symbol);

protected:
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    void drawAxesSkeleton(QPainter &p,
                          const QRectF &plotRect,
                          const QColor &baseCol,
                          const QColor &gridCol) const;
    void drawCandleSkeleton(QPainter &p,
                            const QRectF &plotRect,
                            const QColor &baseCol,
                            const QColor &hiCol) const;

    QTimer *m_timer = nullptr;
    qreal m_phase = 0.0;
    bool m_dark = false;
    QString m_symbol;
};

#endif // CASHFLOOD_VIEWS_CHARTSKELETONWIDGET_H
