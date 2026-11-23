/**
 * @file TransactionService.cpp
 * @brief Implémentation de la validation et de la gestion des transactions (F1, F5).
 * @author Groupe 08
 */

#include "services/TransactionService.h"

#include "db/AccountRepository.h"
#include "db/CategoryRepository.h"
#include "db/TransactionRepository.h"
#include "services/BudgetService.h"

TransactionService::TransactionService(TransactionRepository &transactionRepo,
                                       AccountRepository &accountRepo,
                                       CategoryRepository &categoryRepo,
                                       BudgetService *budgetService,
                                       QObject *parent)
    : QObject(parent)
    , m_transactionRepo(transactionRepo)
    , m_accountRepo(accountRepo)
    , m_categoryRepo(categoryRepo)
    , m_budgetService(budgetService)
{
}

bool TransactionService::add(Transaction &transaction)
{
    m_lastError.clear();
    if (!validate(transaction)) {
        return false;
    }

    if (!m_transactionRepo.insert(transaction)) {
        m_lastError = m_transactionRepo.lastError();
        return false;
    }

    emit transactionsChanged();

    // Réévaluation immédiate des budgets couvrant cette catégorie après une dépense
    if (m_budgetService != nullptr && transaction.kind == TransactionKind::Expense) {
        m_budgetService->checkBudgetsForCategory(transaction.categoryId, transaction.date);
    }

    return true;
}

bool TransactionService::update(const Transaction &transaction)
{
    m_lastError.clear();
    if (transaction.id <= 0) {
        m_lastError = QStringLiteral("Identifiant de transaction invalide.");
        return false;
    }
    if (!validate(transaction)) {
        return false;
    }

    if (!m_transactionRepo.update(transaction)) {
        m_lastError = m_transactionRepo.lastError();
        return false;
    }

    emit transactionsChanged();

    if (m_budgetService != nullptr && transaction.kind == TransactionKind::Expense) {
        m_budgetService->checkBudgetsForCategory(transaction.categoryId, transaction.date);
    }

    return true;
}

bool TransactionService::remove(int id)
{
    m_lastError.clear();
    if (!m_transactionRepo.remove(id)) {
        m_lastError = m_transactionRepo.lastError();
        return false;
    }

    emit transactionsChanged();
    return true;
}

bool TransactionService::findById(int id, Transaction &out) const
{
    if (!m_transactionRepo.findById(id, out)) {
        m_lastError = m_transactionRepo.lastError();
        return false;
    }
    return true;
}

QList<Transaction> TransactionService::search(const TransactionFilter &filter) const
{
    return m_transactionRepo.find(filter);
}

QString TransactionService::lastError() const
{
    return m_lastError;
}

void TransactionService::notifyExternalChange()
{
    emit transactionsChanged();
}

bool TransactionService::validate(const Transaction &transaction) const
{
    if (transaction.amount < 0) {
        m_lastError = QStringLiteral("Le montant d'une transaction doit être positif ou nul.");
        return false;
    }
    if (!transaction.date.isValid()) {
        m_lastError = QStringLiteral("La date de la transaction est invalide.");
        return false;
    }

    Account account;
    if (!m_accountRepo.findById(transaction.accountId, account)) {
        m_lastError = QStringLiteral("Le compte sélectionné n'existe pas.");
        return false;
    }

    Category category;
    if (!m_categoryRepo.findById(transaction.categoryId, category)) {
        m_lastError = QStringLiteral("La catégorie sélectionnée n'existe pas.");
        return false;
    }

    // Contrôle de cohérence : un revenu est interdit sur une catégorie strictement Dépense (et inversement)
    if (transaction.kind == TransactionKind::Income && category.kind == CategoryKind::Expense) {
        m_lastError = QStringLiteral("Impossible d'enregistrer un revenu dans une catégorie de dépenses.");
        return false;
    }
    if (transaction.kind == TransactionKind::Expense && category.kind == CategoryKind::Income) {
        m_lastError = QStringLiteral("Impossible d'enregistrer une dépense dans une catégorie de revenus.");
        return false;
    }

    return true;
}
