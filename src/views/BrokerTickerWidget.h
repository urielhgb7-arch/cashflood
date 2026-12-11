/**
 * @file BrokerTickerWidget.h
 * @brief Bandeau boursier défilant en continu façon terminal broker (60 fps, pause au survol, clic actif).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_BROKERTICKERWIDGET_H
#define CASHFLOOD_VIEWS_BROKERTICKERWIDGET_H

#include <QEvent>
#include <QList>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QRectF>
#include <QString>
#include <QTimer>
#include <QWheelEvent>
#include <QWidget>

/**
 * @brief Représente une entrée affichée dans le ruban défilant des marchés.
 */
struct BrokerTickerItem
{
    QString symbol;
    QString priceText;
    QString changeText;
    bool isUp = true;
    bool hasData = false;
};

/**
 * @brief Ruban horizontal infini défilant à 60 fps avec pause au survol, molette et clic de sélection.
 */
class BrokerTickerWidget : public QWidget
{
    Q_OBJECT

public:
    /**
     * @brief Construit le bandeau défilant boursier.
     * @param parent Widget parent éventuel.
     */
    explicit BrokerTickerWidget(QWidget *parent = nullptr);

    /**
     * @brief Met à jour la liste des actifs et cours affichés dans le bandeau.
     * @param items Liste ordonnée des valeurs boursières/crypto suivies.
     */
    void setItems(const QList<BrokerTickerItem> &items);

    /**
     * @brief Active ou met en pause l'animation continue du bandeau.
     * @param running true pour faire défiler en continu, false pour figer.
     */
    void setRunning(bool running);

signals:
    /**
     * @brief Émis lorsque l'utilisateur clique sur une valeur dans le ruban défilant.
     * @param symbol Symbole boursier cliqué.
     */
    void symbolClicked(const QString &symbol);

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private slots:
    void onStep();

private:
    /** @brief Zone cliquable mémorisée pour chaque actif visible dans le bandeau. */
    struct HitBox
    {
        QRectF rect;
        QString symbol;
    };

    int measureStripWidth() const;
    QString symbolAtPoint(const QPointF &pos) const;

    QList<BrokerTickerItem> m_items;
    QList<HitBox> m_hitBoxes;
    QTimer *m_timer = nullptr;
    qreal m_offset = 0.0;
    int m_stripWidth = 0;
    bool m_running = true;
    bool m_hovered = false;
    QString m_hoveredSymbol;
};

#endif // CASHFLOOD_VIEWS_BROKERTICKERWIDGET_H
