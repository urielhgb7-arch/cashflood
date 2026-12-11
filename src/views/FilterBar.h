/**
 * @file FilterBar.h
 * @brief Barre de recherche épurée avec divulgation progressive des filtres avancés (F5, B4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_FILTERBAR_H
#define CASHFLOOD_VIEWS_FILTERBAR_H

#include "models/TransactionFilter.h"

#include <QWidget>

class AmountStepperWidget;
class AppContext;
class QCheckBox;
class QComboBox;
class RichDateEdit;
class QLineEdit;
class QPushButton;

/**
 * @brief Affiche une barre de recherche simple sur 1 ligne ; les filtres avancés
 *        (catégorie, étiquette, période, montants) se déplient au clic sur 'Filtres'.
 */
class FilterBar : public QWidget
{
    Q_OBJECT

public:
    explicit FilterBar(AppContext &context, QWidget *parent = nullptr);

    TransactionFilter currentFilter() const;

public slots:
    void reloadOptions();
    void resetFilters();

signals:
    void filterChanged(const TransactionFilter &filter);
    void quickTextChanged(const QString &text);

private:
    void emitFilter();

    AppContext &m_context;
    QLineEdit *m_textEdit = nullptr;
    QComboBox *m_accountCombo = nullptr;
    QComboBox *m_kindCombo = nullptr;
    QPushButton *m_advancedToggleBtn = nullptr;
    QWidget *m_advancedPane = nullptr;
    QComboBox *m_categoryCombo = nullptr;
    QComboBox *m_tagCombo = nullptr;
    QCheckBox *m_dateCheck = nullptr;
    RichDateEdit *m_fromEdit = nullptr;
    RichDateEdit *m_toEdit = nullptr;
    AmountStepperWidget *m_minAmountStepper = nullptr;
    AmountStepperWidget *m_maxAmountStepper = nullptr;
};

#endif // CASHFLOOD_VIEWS_FILTERBAR_H
