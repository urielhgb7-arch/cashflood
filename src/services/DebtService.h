/**
 * @file DebtService.h
 * @brief Logique métier des dettes et créances : validation, règlements et synthèse.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_DEBTSERVICE_H
#define CASHFLOOD_SERVICES_DEBTSERVICE_H

#include "models/Debt.h"

#include <QDate>
#include <QList>
#include <QObject>
#include <QString>

class DebtRepository;
class TransactionService;

/**
 * @brief Valide les dettes/créances, enregistre les règlements partiels ou totaux
 *        (avec création optionnelle d'une transaction sur un compte) et calcule la synthèse.
 */
class DebtService : public QObject
{
    Q_OBJECT

public:
    DebtService(DebtRepository &debtRepo,
                TransactionService *transactionService = nullptr,
                QObject *parent = nullptr);

    bool add(Debt &debt);
    bool update(const Debt &debt);
    bool remove(int id);
    bool findById(int id, Debt &out) const;
    QList<Debt> findAll(int kindFilter = -1, bool onlyUnsettled = false) const;
    DebtSummary summary(const QDate &today = QDate::currentDate()) const;

    /**
     * @brief Enregistre un paiement partiel ou total sur une dette/créance.
     * @param debtId Identifiant de la dette.
     * @param paymentAmount Montant réglé (> 0 et <= reste dû).
     * @param accountId Compte optionnel à impacter (> 0 pour créer automatiquement la transaction).
     * @param categoryId Catégorie associée si accountId > 0 (1 "Non catégorisé" par défaut).
     * @param date Date du règlement.
     */
    bool recordPayment(int debtId,
                       qint64 paymentAmount,
                       int accountId = 0,
                       int categoryId = 1,
                       const QDate &date = QDate::currentDate());

    QList<Debt> dueSoonOrOverdue(const QDate &today = QDate::currentDate(), int withinDays = 3) const;
    QString lastError() const;

signals:
    void debtsChanged();
    void debtSettled(int debtId, const QString &title, DebtKind kind);

private:
    bool validate(const Debt &debt) const;

    DebtRepository &m_debtRepo;
    TransactionService *m_transactionService = nullptr;
    mutable QString m_lastError;
};

#endif // CASHFLOOD_SERVICES_DEBTSERVICE_H
