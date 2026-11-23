/**
 * @file ImportExportService.cpp
 * @brief Implémentation de l'import/export CSV (;) et JSON UTF-8 (B3).
 * @author Groupe 08
 */

#include "services/ImportExportService.h"

#include "db/AccountRepository.h"
#include "db/CategoryRepository.h"
#include "db/TransactionRepository.h"
#include "services/TransactionService.h"

#include <QFile>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTextStream>

namespace {

QString sanitizeCsvCell(const QString &value)
{
    QString clean = value;
    clean.replace(QLatin1Char(';'), QLatin1Char(','));
    clean.replace(QLatin1Char('\r'), QLatin1Char(' '));
    clean.replace(QLatin1Char('\n'), QLatin1Char(' '));
    return clean;
}

} // namespace

ImportExportService::ImportExportService(TransactionRepository &transactionRepo,
                                         AccountRepository &accountRepo,
                                         CategoryRepository &categoryRepo,
                                         TransactionService *transactionService,
                                         QObject *parent)
    : QObject(parent)
    , m_transactionRepo(transactionRepo)
    , m_accountRepo(accountRepo)
    , m_categoryRepo(categoryRepo)
    , m_transactionService(transactionService)
{
}

bool ImportExportService::exportCsv(const QString &path, const TransactionFilter &filter) const
{
    m_lastError.clear();
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        m_lastError = QStringLiteral("Impossible d'écrire le fichier CSV : %1").arg(file.errorString());
        return false;
    }

    // Indexation des noms de comptes et catégories pour éviter des requêtes SQL dans la boucle
    QHash<int, QString> accountNames;
    for (const Account &acc : m_accountRepo.findAll()) {
        accountNames.insert(acc.id, acc.name);
    }
    QHash<int, QString> categoryNames;
    for (const Category &cat : m_categoryRepo.findAll()) {
        categoryNames.insert(cat.id, cat.name);
    }

    QTextStream out(&file);
    out.setCodec("UTF-8");
    out << "date;compte;categorie;type;montant;description\n";

    const QList<Transaction> rows = m_transactionRepo.find(filter);
    for (const Transaction &tx : rows) {
        out << tx.date.toString(Qt::ISODate) << ';'
            << sanitizeCsvCell(accountNames.value(tx.accountId)) << ';'
            << sanitizeCsvCell(categoryNames.value(tx.categoryId)) << ';'
            << toString(tx.kind) << ';'
            << tx.amount << ';'
            << sanitizeCsvCell(tx.description) << '\n';
    }

    return true;
}

bool ImportExportService::exportJson(const QString &path) const
{
    m_lastError.clear();
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        m_lastError = QStringLiteral("Impossible d'écrire le fichier JSON : %1").arg(file.errorString());
        return false;
    }

    QJsonArray accountsArr;
    for (const Account &acc : m_accountRepo.findAll()) {
        QJsonObject obj;
        obj.insert(QStringLiteral("id"), acc.id);
        obj.insert(QStringLiteral("name"), acc.name);
        obj.insert(QStringLiteral("type"), toString(acc.type));
        obj.insert(QStringLiteral("initialBalance"), static_cast<double>(acc.initialBalance));
        obj.insert(QStringLiteral("currency"), acc.currency);
        obj.insert(QStringLiteral("color"), acc.color);
        obj.insert(QStringLiteral("position"), acc.position);
        accountsArr.append(obj);
    }

    QJsonArray categoriesArr;
    for (const Category &cat : m_categoryRepo.findAll()) {
        QJsonObject obj;
        obj.insert(QStringLiteral("id"), cat.id);
        obj.insert(QStringLiteral("name"), cat.name);
        obj.insert(QStringLiteral("kind"), toString(cat.kind));
        obj.insert(QStringLiteral("color"), cat.color);
        obj.insert(QStringLiteral("icon"), cat.icon);
        categoriesArr.append(obj);
    }

    QHash<int, QString> accountNames;
    for (const Account &acc : m_accountRepo.findAll()) {
        accountNames.insert(acc.id, acc.name);
    }
    QHash<int, QString> categoryNames;
    for (const Category &cat : m_categoryRepo.findAll()) {
        categoryNames.insert(cat.id, cat.name);
    }

    QJsonArray transactionsArr;
    for (const Transaction &tx : m_transactionRepo.find()) {
        QJsonObject obj;
        obj.insert(QStringLiteral("date"), tx.date.toString(Qt::ISODate));
        obj.insert(QStringLiteral("account"), accountNames.value(tx.accountId));
        obj.insert(QStringLiteral("category"), categoryNames.value(tx.categoryId));
        obj.insert(QStringLiteral("kind"), toString(tx.kind));
        obj.insert(QStringLiteral("amount"), static_cast<double>(tx.amount));
        obj.insert(QStringLiteral("description"), tx.description);
        transactionsArr.append(obj);
    }

    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("accounts"), accountsArr);
    root.insert(QStringLiteral("categories"), categoriesArr);
    root.insert(QStringLiteral("transactions"), transactionsArr);

    const QJsonDocument doc(root);
    if (file.write(doc.toJson(QJsonDocument::Indented)) < 0) {
        m_lastError = QStringLiteral("Erreur d'écriture du fichier JSON.");
        return false;
    }

    return true;
}

ImportResult ImportExportService::importCsv(const QString &path, int accountId)
{
    m_lastError.clear();
    ImportResult result;

    Account fallbackAccount;
    if (!m_accountRepo.findById(accountId, fallbackAccount)) {
        m_lastError = QStringLiteral("Le compte cible sélectionné pour l'import est introuvable.");
        result.errors.append(m_lastError);
        return result;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_lastError = QStringLiteral("Impossible de lire le fichier CSV : %1").arg(file.errorString());
        result.errors.append(m_lastError);
        return result;
    }

    // Correspondances insensibles à la casse pour résoudre les comptes et catégories par nom
    QHash<QString, int> accountsByName;
    for (const Account &acc : m_accountRepo.findAll()) {
        accountsByName.insert(acc.name.trimmed().toLower(), acc.id);
    }
    QHash<QString, int> categoriesByName;
    for (const Category &cat : m_categoryRepo.findAll()) {
        categoriesByName.insert(cat.name.trimmed().toLower(), cat.id);
    }
    const int defaultCatId = m_categoryRepo.defaultCategoryId();

    QTextStream in(&file);
    in.setCodec("UTF-8");

    QList<Transaction> validTransactions;
    int lineNumber = 0;
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        ++lineNumber;
        if (line.isEmpty()) {
            continue;
        }
        // Ignore la ligne d'en-tête standard
        if (lineNumber == 1 && line.toLower().startsWith(QStringLiteral("date;"))) {
            continue;
        }

        const QStringList cols = line.split(QLatin1Char(';'));
        if (cols.size() < 6) {
            ++result.skipped;
            result.errors.append(QStringLiteral("Ligne %1 : 6 colonnes attendues (date;compte;categorie;type;montant;description).")
                                     .arg(lineNumber));
            continue;
        }

        const QDate date = QDate::fromString(cols.at(0).trimmed(), Qt::ISODate);
        if (!date.isValid()) {
            ++result.skipped;
            result.errors.append(QStringLiteral("Ligne %1 : date invalide '%2' (format AAAA-MM-JJ attendu).")
                                     .arg(lineNumber)
                                     .arg(cols.at(0).trimmed()));
            continue;
        }

        bool kindOk = false;
        const TransactionKind kind = transactionKindFromString(cols.at(3).trimmed().toLower(), &kindOk);
        if (!kindOk) {
            ++result.skipped;
            result.errors.append(QStringLiteral("Ligne %1 : type inconnu '%2' ('income' ou 'expense' attendu).")
                                     .arg(lineNumber)
                                     .arg(cols.at(3).trimmed()));
            continue;
        }

        bool amountOk = false;
        const qint64 amount = cols.at(4).trimmed().toLongLong(&amountOk);
        if (!amountOk || amount < 0) {
            ++result.skipped;
            result.errors.append(QStringLiteral("Ligne %1 : montant entier positif attendu ('%2').")
                                     .arg(lineNumber)
                                     .arg(cols.at(4).trimmed()));
            continue;
        }

        const QString accName = cols.at(1).trimmed().toLower();
        const QString catName = cols.at(2).trimmed().toLower();

        Transaction tx;
        tx.date = date;
        tx.accountId = accountsByName.value(accName, accountId);
        tx.categoryId = categoriesByName.value(catName, defaultCatId);
        tx.kind = kind;
        tx.amount = amount;
        tx.description = cols.mid(5).join(QStringLiteral(";")).trimmed();
        validTransactions.append(tx);
    }

    if (!validTransactions.isEmpty()) {
        if (!m_transactionRepo.insertMany(validTransactions)) {
            m_lastError = m_transactionRepo.lastError();
            result.errors.append(m_lastError);
            result.skipped += validTransactions.size();
            return result;
        }
        result.imported = validTransactions.size();
        if (m_transactionService != nullptr) {
            m_transactionService->notifyExternalChange();
        }
    }

    return result;
}

ImportResult ImportExportService::importJson(const QString &path)
{
    m_lastError.clear();
    ImportResult result;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_lastError = QStringLiteral("Impossible de lire le fichier JSON : %1").arg(file.errorString());
        result.errors.append(m_lastError);
        return result;
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        m_lastError = QStringLiteral("Fichier JSON invalide : %1").arg(parseError.errorString());
        result.errors.append(m_lastError);
        return result;
    }

    const QList<Account> existingAccounts = m_accountRepo.findAll();
    if (existingAccounts.isEmpty()) {
        m_lastError = QStringLiteral("Créez au moins un compte avant d'importer un fichier JSON.");
        result.errors.append(m_lastError);
        return result;
    }
    const int fallbackAccountId = existingAccounts.first().id;
    const int defaultCatId = m_categoryRepo.defaultCategoryId();

    QHash<QString, int> accountsByName;
    for (const Account &acc : existingAccounts) {
        accountsByName.insert(acc.name.trimmed().toLower(), acc.id);
    }
    QHash<QString, int> categoriesByName;
    for (const Category &cat : m_categoryRepo.findAll()) {
        categoriesByName.insert(cat.name.trimmed().toLower(), cat.id);
    }

    const QJsonArray txArray = doc.object().value(QStringLiteral("transactions")).toArray();
    QList<Transaction> validTransactions;

    for (int i = 0; i < txArray.size(); ++i) {
        if (!txArray.at(i).isObject()) {
            ++result.skipped;
            result.errors.append(QStringLiteral("Entrée #%1 : objet JSON attendu.").arg(i + 1));
            continue;
        }
        const QJsonObject obj = txArray.at(i).toObject();
        const QDate date = QDate::fromString(obj.value(QStringLiteral("date")).toString(), Qt::ISODate);
        bool kindOk = false;
        const TransactionKind kind =
            transactionKindFromString(obj.value(QStringLiteral("kind")).toString().toLower(), &kindOk);
        const qint64 amount = static_cast<qint64>(obj.value(QStringLiteral("amount")).toDouble(-1.0));

        if (!date.isValid() || !kindOk || amount < 0) {
            ++result.skipped;
            result.errors.append(QStringLiteral("Entrée #%1 : date, type ou montant invalide.").arg(i + 1));
            continue;
        }

        Transaction tx;
        tx.date = date;
        tx.accountId = accountsByName.value(obj.value(QStringLiteral("account")).toString().trimmed().toLower(),
                                            fallbackAccountId);
        tx.categoryId = categoriesByName.value(obj.value(QStringLiteral("category")).toString().trimmed().toLower(),
                                               defaultCatId);
        tx.kind = kind;
        tx.amount = amount;
        tx.description = obj.value(QStringLiteral("description")).toString();
        validTransactions.append(tx);
    }

    if (!validTransactions.isEmpty()) {
        if (!m_transactionRepo.insertMany(validTransactions)) {
            m_lastError = m_transactionRepo.lastError();
            result.errors.append(m_lastError);
            result.skipped += validTransactions.size();
            return result;
        }
        result.imported = validTransactions.size();
        if (m_transactionService != nullptr) {
            m_transactionService->notifyExternalChange();
        }
    }

    return result;
}

QString ImportExportService::lastError() const
{
    return m_lastError;
}
