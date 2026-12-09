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
 * @brief Impact financier initial lors de la création d'un prêt ou d'une dette.
 */
enum class DebtInitialImpact
{
    None = 0,          ///< Suivi seul sans mouvement de compte initial
    CreditAccount = 1, ///< L'argent reçu tombe dans le compte choisi (Revenu)
    ExpenseAccount = 2 ///< L'argent prêté/sorti devient une dépense sur le compte choisi
};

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

    /**
     * @brief Crée un prêt/dette en imputant éventuellement son montant sur un compte (crédit ou dépense).
     * @param debt Définition du prêt ou de la dette à enregistrer.
     * @param impact Nature du mouvement initial (aucun, crédit compte ou dépense compte).
     * @param accountId Identifiant du compte concerné si impact != None.
     * @param categoryId Catégorie associée au mouvement (1 "Non catégorisé" par défaut).
     * @return true si le mouvement éventuel et l'insertion ont réussi.
     */
    bool addWithInitialMovement(Debt &debt,
                                DebtInitialImpact impact,
                                int accountId = 0,
                                int categoryId = 1);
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
