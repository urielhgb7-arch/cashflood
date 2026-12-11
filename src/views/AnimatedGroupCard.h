/**
 * @file AnimatedGroupCard.h
 * @brief Carte de groupe dépliable avec barre de couleur et animation fluide (Transactions / BRVM).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_ANIMATEDGROUPCARD_H
#define CASHFLOOD_VIEWS_ANIMATEDGROUPCARD_H

#include <QColor>
#include <QFrame>
#include <QString>

class QLabel;
class QVBoxLayout;
class QWidget;

/**
 * @brief Conteneur visuel bordé présentant un en-tête coloré et des lignes cliquables,
 *        animé à l'apparition et lors du pliage/dépliage.
 */
class AnimatedGroupCard : public QFrame
{
    Q_OBJECT

public:
    /**
     * @brief Construit une carte de groupe repliable.
     * @param title Titre du groupe (ex. "Décembre 2026", "Transport", "BRVM").
     * @param countBadge Pastille de décompte (ex. "5 op.", "3 actifs").
     * @param rightSummary Résumé aligné à droite (ex. "+80 000 XOF").
     * @param accentColor Couleur thématique du groupe (barre verticale + pastille).
     * @param summaryColor Couleur du texte de résumé à droite.
     * @param animDelayMs Délai d'entrée échelonné en ms pour l'effet visuel de regroupement.
     * @param parent Widget parent.
     */
    AnimatedGroupCard(const QString &title,
                      const QString &countBadge,
                      const QString &rightSummary,
                      const QColor &accentColor,
                      const QColor &summaryColor,
                      int animDelayMs = 0,
                      QWidget *parent = nullptr);

    /** @brief Ajoute une ligne widget à l'intérieur du corps du groupe. */
    void addRowWidget(QWidget *rowWidget);

    /** @brief Plie ou déplie le corps avec animation de hauteur fluide. */
    void setExpanded(bool expanded);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QFrame *m_header = nullptr;
    QLabel *m_chevronLabel = nullptr;
    QWidget *m_body = nullptr;
    QVBoxLayout *m_bodyLayout = nullptr;
    bool m_expanded = true;
};

#endif // CASHFLOOD_VIEWS_ANIMATEDGROUPCARD_H
