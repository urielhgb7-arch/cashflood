/**
 * @file AccountService.cpp
 * @brief Implémentation de la logique métier des comptes financiers (F2).
 * @author Groupe 08
 */

#include "services/AccountService.h"

#include "db/AccountRepository.h"
#include "db/TransactionRepository.h"

AccountService::AccountService(AccountRepository &accountRepo,
                               TransactionRepository &transactionRepo,
                               QObject *parent)
    : QObject(parent)
    , m_accountRepo(accountRepo)
    , m_transactionRepo(transactionRepo)
{
}

bool AccountService::create(Account &account)
{
    m_lastError.clear();
    account.name = account.name.trimmed();
    if (account.name.isEmpty()) {
        m_lastError = QStringLiteral("Le nom du compte ne peut pas être vide.");
        return false;
    }

    if (account.currency.trimmed().isEmpty()) {
        account.currency = QStringLiteral("XOF");
    }

    // Place automatiquement un nouveau compte en fin de liste si aucune position n'est fournie
    if (account.position <= 0) {
        account.position = m_accountRepo.findAll().size();
    }

    if (!m_accountRepo.insert(account)) {
        m_lastError = m_accountRepo.lastError();
        return false;
    }

    emit accountsChanged();
    return true;
}

bool AccountService::update(const Account &account)
{
    m_lastError.clear();
    if (account.id <= 0) {
        m_lastError = QStringLiteral("Identifiant de compte invalide.");
        return false;
    }

    Account sanitized = account;
    sanitized.name = sanitized.name.trimmed();
    if (sanitized.name.isEmpty()) {
        m_lastError = QStringLiteral("Le nom du compte ne peut pas être vide.");
        return false;
    }
    if (sanitized.currency.trimmed().isEmpty()) {
        sanitized.currency = QStringLiteral("XOF");
    }

    if (!m_accountRepo.update(sanitized)) {
        m_lastError = m_accountRepo.lastError();
        return false;
    }

    emit accountsChanged();
    return true;
}

bool AccountService::remove(int id, bool deleteTransactions)
{
    m_lastError.clear();
    if (id <= 0) {
        m_lastError = QStringLiteral("Identifiant de compte invalide.");
        return false;
    }

    // Vérification explicite de la présence de transactions avant suppression
    TransactionFilter filter;
    filter.accountId = id;
    const QList<Transaction> linked = m_transactionRepo.find(filter);

    if (!deleteTransactions && !linked.isEmpty()) {
        m_lastError = QStringLiteral(
            "Ce compte contient encore %1 transaction(s). Supprimez-les ou confirmez la suppression complète.")
                          .arg(linked.size());
        return false;
    }

    if (deleteTransactions && !linked.isEmpty()) {
        if (!m_transactionRepo.removeByAccount(id)) {
            m_lastError = m_transactionRepo.lastError();
            return false;
        }
    }

    if (!m_accountRepo.remove(id)) {
        m_lastError = m_accountRepo.lastError();
        return false;
    }

    emit accountsChanged();
    return true;
}

bool AccountService::reorder(const QList<int> &orderedIds)
{
    m_lastError.clear();
    if (!m_accountRepo.updatePositions(orderedIds)) {
        m_lastError = m_accountRepo.lastError();
        return false;
    }

    emit accountsChanged();
    return true;
}

QList<Account> AccountService::findAll() const
{
    return m_accountRepo.findAll();
}

bool AccountService::findById(int id, Account &out) const
{
    if (!m_accountRepo.findById(id, out)) {
        m_lastError = m_accountRepo.lastError();
        return false;
    }
    return true;
}

qint64 AccountService::rawBalanceOf(int accountId) const
{
    Account account;
    if (!m_accountRepo.findById(accountId, account)) {
        return 0;
    }

    // Solde brut = solde initial + revenus - dépenses (tout en entiers qint64)
    const qint64 incomes = m_transactionRepo.total(accountId, TransactionKind::Income);
    const qint64 expenses = m_transactionRepo.total(accountId, TransactionKind::Expense);
    return account.initialBalance + incomes - expenses;
}

qint64 AccountService::balanceOf(int accountId) const
{
    return qMax<qint64>(0, rawBalanceOf(accountId));
}

qint64 AccountService::deficitOf(int accountId) const
{
    return qMax<qint64>(0, -rawBalanceOf(accountId));
}

qint64 AccountService::totalBalance() const
{
    qint64 sum = 0;
    const QList<Account> accounts = m_accountRepo.findAll();
    for (const Account &acc : accounts) {
        sum += balanceOf(acc.id);
    }
    return sum;
}

qint64 AccountService::rawTotalBalance() const
{
    qint64 sum = 0;
    const QList<Account> accounts = m_accountRepo.findAll();
    for (const Account &acc : accounts) {
        sum += rawBalanceOf(acc.id);
    }
    return sum;
}

qint64 AccountService::totalDeficit() const
{
    qint64 sum = 0;
    const QList<Account> accounts = m_accountRepo.findAll();
    for (const Account &acc : accounts) {
        sum += deficitOf(acc.id);
    }
    return sum;
}

bool AccountService::canAfford(int accountId,
                               qint64 expenseAmount,
                               int ignoreTransactionId,
                               qint64 *availableOut) const
{
    qint64 available = rawBalanceOf(accountId);
    if (ignoreTransactionId > 0) {
        Transaction existing;
        if (m_transactionRepo.findById(ignoreTransactionId, existing) && existing.accountId == accountId) {
            available += (existing.kind == TransactionKind::Expense) ? existing.amount : -existing.amount;
        }
    }
    if (availableOut != nullptr) {
        *availableOut = qMax<qint64>(0, available);
    }
    return (available >= expenseAmount);
}

QString AccountService::lastError() const
{
    return m_lastError;
}
