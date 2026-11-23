/**
 * @file FilterBar.h
 * @brief Barre de recherche et de filtrage multicritère des transactions (F5, B4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_FILTERBAR_H
#define CASHFLOOD_VIEWS_FILTERBAR_H

#include "models/TransactionFilter.h"

#include <QWidget>

class AppContext;
class QCheckBox;
class QComboBox;
class QDateEdit;
class QLineEdit;
class QSpinBox;

/**
 * @brief Regroupe les contrôles de filtre (texte, dates, compte, catégorie, type, montants, étiquette).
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
    QComboBox *m_categoryCombo = nullptr;
    QComboBox *m_kindCombo = nullptr;
    QComboBox *m_tagCombo = nullptr;
    QCheckBox *m_dateCheck = nullptr;
    QDateEdit *m_fromEdit = nullptr;
    QDateEdit *m_toEdit = nullptr;
    QSpinBox *m_minAmountSpin = nullptr;
    QSpinBox *m_maxAmountSpin = nullptr;
};

#endif // CASHFLOOD_VIEWS_FILTERBAR_H
