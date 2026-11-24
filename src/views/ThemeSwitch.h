/**
 * @file ThemeSwitch.h
 * @brief Bouton interrupteur (toggle switch) animé pour basculer entre thème clair et sombre (B1).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_THEMESWITCH_H
#define CASHFLOOD_VIEWS_THEMESWITCH_H

#include <QAbstractButton>

class QPropertyAnimation;

/**
 * @brief Interrupteur tactile minimaliste (piste pilule + curseur animé + icône soleil/lune).
 */
class ThemeSwitch : public QAbstractButton
{
    Q_OBJECT
    Q_PROPERTY(qreal thumbPosition READ thumbPosition WRITE setThumbPosition)

public:
    explicit ThemeSwitch(QWidget *parent = nullptr);

    QSize sizeHint() const override;

    qreal thumbPosition() const;
    void setThumbPosition(qreal pos);

    /**
     * @brief Synchronise visuellement l'interrupteur sans réémettre le signal clicked().
     */
    void setDarkChecked(bool dark, bool animate = true);

protected:
    void paintEvent(QPaintEvent *event) override;
    void checkStateSet() override;
    void nextCheckState() override;

private:
    qreal m_thumbPosition = 0.0;
    QPropertyAnimation *m_animation = nullptr;
};

#endif // CASHFLOOD_VIEWS_THEMESWITCH_H
