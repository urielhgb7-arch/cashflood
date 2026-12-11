/**
 * @file AmountStepperWidget.h
 * @brief Contrôle numérique graphique en pilule avec boutons +/- et saisie directe optionnelle.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_AMOUNTSTEPPERWIDGET_H
#define CASHFLOOD_VIEWS_AMOUNTSTEPPERWIDGET_H

#include <QFrame>
#include <QString>

class QLabel;
class QLineEdit;
class QPushButton;

/**
 * @brief Remplace QSpinBox pour les montants Min/Max ou les saisies de virement
 *        sans flèches verticales système grises.
 */
class AmountStepperWidget : public QFrame
{
    Q_OBJECT

public:
    /**
     * @brief Construit un sélecteur de montant graphique.
     * @param tag Libellé court affiché à gauche (ex. "Min", "Max", "Montant").
     * @param step Pas d'incrémentation/décrémentation au clic sur + ou -.
     * @param unlimitedWhenNegative Si true, toute valeur < 0 s'affiche "Illimité".
     * @param parent Widget parent.
     */
    explicit AmountStepperWidget(const QString &tag,
                                 qint64 step = 10000,
                                 bool unlimitedWhenNegative = true,
                                 QWidget *parent = nullptr);

    /** @brief Retourne la valeur entière courante (< 0 si Illimité). */
    qint64 value() const;

    /** @brief Définit la valeur courante et met à jour l'affichage. */
    void setValue(qint64 value);

    /** @brief Borne la plage autorisée (min peut valoir -1 si Illimité). */
    void setRange(qint64 minVal, qint64 maxVal);

    /** @brief Définit le suffixe de devise affiché (ex. "XOF"). */
    void setCurrencySuffix(const QString &suffix);

signals:
    void valueChanged(qint64 value);

private:
    void stepBy(qint64 delta);
    void commitText();
    void refreshDisplay();

    QString m_tag;
    QString m_suffix = QStringLiteral("XOF");
    qint64 m_step = 10000;
    bool m_unlimitedWhenNegative = true;
    qint64 m_min = -1;
    qint64 m_max = 1000000000;
    qint64 m_value = -1;

    QLabel *m_tagLabel = nullptr;
    QPushButton *m_minusBtn = nullptr;
    QLineEdit *m_edit = nullptr;
    QPushButton *m_plusBtn = nullptr;
};

#endif // CASHFLOOD_VIEWS_AMOUNTSTEPPERWIDGET_H
