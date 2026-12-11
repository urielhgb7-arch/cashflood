/**
 * @file MacDockWidget.h
 * @brief Dock flottant style macOS avec agrandissement cosinus, point actif et bulle tooltip.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_MACDOCKWIDGET_H
#define CASHFLOOD_VIEWS_MACDOCKWIDGET_H

#include "models/Enums.h"
#include "views/UiIcons.h"

#include <QList>
#include <QRectF>
#include <QString>
#include <QWidget>

class QTimer;

/**
 * @brief Barre de navigation flottante en bas de l'écran remplaçant les onglets classiques.
 */
class MacDockWidget : public QWidget
{
    Q_OBJECT

public:
    /**
     * @brief Entrée individuelle (page ou utilitaire) affichée dans le Dock macOS.
     */
    struct Item
    {
        QString label;
        QString tooltip;
        UiIcons::Kind icon = UiIcons::Kind::Dashboard;
        int pageIndex = -1;
        QString utilityKey;
        bool isDivider = false;
        int badgeCount = 0;
        qreal currentScale = 1.0;
        qreal targetScale = 1.0;
        QRectF hitRect;
    };

    explicit MacDockWidget(QWidget *parent = nullptr);

    void addPageItem(const QString &label,
                     const QString &tooltip,
                     UiIcons::Kind icon,
                     int pageIndex);
    void addDivider();
    void addUtilityItem(const QString &label,
                        const QString &tooltip,
                        UiIcons::Kind icon,
                        const QString &utilityKey);

    void setActivePage(int pageIndex);
    void setBadgeCount(int pageIndex, int count);
    void setThemeMode(ThemeMode mode);
    /** @brief Met à jour la couleur d'accent du Dock selon le thème visuel choisi. */
    void setAccentColors(const QColor &accent, const QColor &accentInk);

    QSize sizeHint() const override;

signals:
    void pageSelected(int pageIndex);
    void utilityTriggered(const QString &utilityKey);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    void updateTargets(int mouseX);
    void stepAnimation();
    int hitTest(const QPoint &pos) const;
    int preferredWidth() const;

    QList<Item> m_items;
    int m_activePage = 0;
    int m_hoveredIndex = -1;
    bool m_mouseInside = false;
    ThemeMode m_theme = ThemeMode::Light;
    QColor m_accent = QColor(QStringLiteral("#D4F026"));
    QColor m_accentInk = QColor(QStringLiteral("#0E1102"));
    QTimer *m_animTimer = nullptr;
};

#endif // CASHFLOOD_VIEWS_MACDOCKWIDGET_H
