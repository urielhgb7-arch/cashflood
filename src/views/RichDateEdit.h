/**
 * @file RichDateEdit.h
 * @brief Sélecteur de date complet Année / Mois / Semaine ISO / Jour remplaçant QDateEdit.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_RICHDATEEDIT_H
#define CASHFLOOD_VIEWS_RICHDATEEDIT_H

#include <QDate>
#include <QString>
#include <QWidget>

class QPushButton;

/**
 * @brief Bouton de sélection de date ouvrant un calendrier complet (Année, Mois, Semaine Sxx, Jour).
 */
class RichDateEdit : public QWidget
{
    Q_OBJECT

public:
    explicit RichDateEdit(const QDate &initialDate = QDate::currentDate(), QWidget *parent = nullptr);

    QDate date() const;
    void setDate(const QDate &date);

    void setDisplayFormat(const QString &format);
    QString displayFormat() const;

signals:
    void dateChanged(const QDate &date);
    void weekRangeSelected(const QDate &monday, const QDate &sunday);

private slots:
    void openPopup();

private:
    void refreshButtonText();

    QDate m_date;
    QString m_format = QStringLiteral("dd/MM/yyyy");
    QPushButton *m_triggerBtn = nullptr;
};

#endif // CASHFLOOD_VIEWS_RICHDATEEDIT_H
