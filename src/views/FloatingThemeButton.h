/**
 * @file FloatingThemeButton.h
 * @brief Bouton Option A (38x38 px aligné) pour basculer entre thème clair et thème sombre.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_FLOATINGTHEMEBUTTON_H
#define CASHFLOOD_VIEWS_FLOATINGTHEMEBUTTON_H

#include <QAbstractButton>

class QPropertyAnimation;

/**
 * @brief Bouton carré arrondi (38x38 px) aligné sur la barre d'actions, avec rotation
 *        et morphing soleil/lune servant d'origine à la transition radiale clair/sombre.
 */
class FloatingThemeButton : public QAbstractButton
{
    Q_OBJECT
    Q_PROPERTY(qreal spinAngle READ spinAngle WRITE setSpinAngle)
    Q_PROPERTY(qreal darkFactor READ darkFactor WRITE setDarkFactor)

public:
    explicit FloatingThemeButton(QWidget *parent = nullptr);

    QSize sizeHint() const override;
    qreal spinAngle() const;
    void setSpinAngle(qreal angle);
    qreal darkFactor() const;
    void setDarkFactor(qreal factor);

    void setDarkState(bool dark, bool animate = true);

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    qreal m_spinAngle = 0.0;
    qreal m_darkFactor = 0.0;
    bool m_hovered = false;
    QPropertyAnimation *m_spinAnim = nullptr;
    QPropertyAnimation *m_morphAnim = nullptr;
};

#endif // CASHFLOOD_VIEWS_FLOATINGTHEMEBUTTON_H
