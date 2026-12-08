/**
 * @file CommandPaletteDialog.cpp
 * @brief Implémentation de la palette Ctrl+K (navigation + saisie rapide "+4500 transport").
 * @author Groupe 08
 */

#include "views/CommandPaletteDialog.h"

#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/CategoryService.h"
#include "services/SettingsService.h"
#include "services/StockService.h"
#include "services/TransactionService.h"
#include "utils/AppInfo.h"

#include <QDate>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QRegularExpression>
#include <QVBoxLayout>

namespace {

/**
 * @brief Types d'actions exécutables depuis la palette Ctrl+K.
 */
enum ActionType
{
    ActPage = 1,
    ActSimulator,
    ActPrivacy,
    ActTheme,
    ActSymbol,
    ActQuickTx
};

} // namespace

CommandPaletteDialog::CommandPaletteDialog(AppContext &context, QWidget *parent)
    : QDialog(parent)
    , m_context(context)
{
    setWindowTitle(QStringLiteral("Palette de commandes"));
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setMinimumWidth(520);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(10);

    auto *hint = new QLabel(
        QStringLiteral("Tapez un écran, un titre (SNTS, BTC) ou une opération (-4500 transport, +150000 salaire)"),
        this);
    hint->setProperty("muted", true);
    hint->setWordWrap(true);

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(QStringLiteral("Rechercher ou saisir une commande... (Échap pour fermer)"));

    m_resultsList = new QListWidget(this);
    m_resultsList->setMinimumHeight(270);

    layout->addWidget(hint);
    layout->addWidget(m_searchEdit);
    layout->addWidget(m_resultsList, 1);

    connect(m_searchEdit, &QLineEdit::textChanged, this, &CommandPaletteDialog::rebuildResults);
    connect(m_resultsList, &QListWidget::itemActivated, this, &CommandPaletteDialog::executeItem);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, [this]() {
        if (m_resultsList->currentItem() != nullptr) {
            executeItem(m_resultsList->currentItem());
        } else if (m_resultsList->count() > 0) {
            executeItem(m_resultsList->item(0));
        }
    });

    rebuildResults(QString());
    m_searchEdit->setFocus();
}

bool CommandPaletteDialog::tryQuickAddTransaction(const QString &raw, QString *summaryOut) const
{
    static const QRegularExpression re(QStringLiteral("^\\s*([+-]?)\\s*(\\d+)\\s+(.+?)\\s*$"));
    const QRegularExpressionMatch m = re.match(raw);
    if (!m.hasMatch()) {
        return false;
    }
    const QString sign = m.captured(1);
    const qint64 amount = m.captured(2).toLongLong();
    const QString desc = m.captured(3).trimmed();
    if (amount <= 0 || desc.isEmpty()) {
        return false;
    }

    const TransactionKind kind = (sign == QStringLiteral("+")) ? TransactionKind::Income : TransactionKind::Expense;
    if (summaryOut != nullptr) {
        *summaryOut = QStringLiteral("Saisie express : %1 %2 (%3)")
                            .arg(kind == TransactionKind::Income ? QStringLiteral("Revenu") : QStringLiteral("Dépense"),
                                 AppInfo::formatAmount(amount),
                                 desc);
    }
    return true;
}

void CommandPaletteDialog::rebuildResults(const QString &query)
{
    m_resultsList->clear();
    const QString clean = query.trimmed();

    QString quickLabel;
    if (tryQuickAddTransaction(clean, &quickLabel)) {
        auto *item = new QListWidgetItem(quickLabel, m_resultsList);
        item->setData(Qt::UserRole, ActQuickTx);
        item->setData(Qt::UserRole + 1, clean);
        m_resultsList->setCurrentRow(0);
    }

    struct PageEntry { int idx; QString label; };
    const QList<PageEntry> pages = {
        {0, QStringLiteral("Aller à : Accueil / Tableau de bord")},
        {1, QStringLiteral("Aller à : Opérations & Transactions")},
        {2, QStringLiteral("Aller à : Comptes bancaires & Wallets")},
        {3, QStringLiteral("Aller à : Catégories & Règles auto")},
        {4, QStringLiteral("Aller à : Budgets & Tirelires")},
        {5, QStringLiteral("Aller à : Échéances & Abonnements")},
        {6, QStringLiteral("Aller à : Dettes & Optimiseur Snowball")},
        {7, QStringLiteral("Aller à : Analyses, Heatmap GitHub & Flux Sankey")},
        {8, QStringLiteral("Aller à : Bourse, BRVM & Pôle Crypto")}
    };

    for (const PageEntry &p : pages) {
        if (clean.isEmpty() || p.label.contains(clean, Qt::CaseInsensitive)) {
            auto *item = new QListWidgetItem(p.label, m_resultsList);
            item->setData(Qt::UserRole, ActPage);
            item->setData(Qt::UserRole + 1, p.idx);
        }
    }

    auto addAction = [this, &clean](const QString &label, int actType) {
        if (clean.isEmpty() || label.contains(clean, Qt::CaseInsensitive)) {
            auto *item = new QListWidgetItem(label, m_resultsList);
            item->setData(Qt::UserRole, actType);
        }
    };
    addAction(QStringLiteral("Ouvrir : Simulateur Trading, Paiement & Investissement"), ActSimulator);
    addAction(QStringLiteral("Basculer : Mode Discret / Masquer les montants (Ctrl+H)"), ActPrivacy);
    addAction(QStringLiteral("Basculer : Thème Clair / Sombre (Ctrl+T)"), ActTheme);

    for (const MarketAsset &cat : StockService::marketCatalog()) {
        const QString txt = QStringLiteral("Marché [%1] : %2 (%3)").arg(cat.market, cat.name, cat.symbol);
        if (clean.isEmpty() || txt.contains(clean, Qt::CaseInsensitive)) {
            auto *item = new QListWidgetItem(txt, m_resultsList);
            item->setData(Qt::UserRole, ActSymbol);
            item->setData(Qt::UserRole + 1, cat.symbol);
        }
    }

    if (m_resultsList->count() > 0 && m_resultsList->currentRow() < 0) {
        m_resultsList->setCurrentRow(0);
    }
}

void CommandPaletteDialog::executeItem(QListWidgetItem *item)
{
    if (item == nullptr) {
        return;
    }
    const int act = item->data(Qt::UserRole).toInt();
    if (act == ActPage) {
        emit navigateRequested(item->data(Qt::UserRole + 1).toInt());
        accept();
        return;
    }
    if (act == ActSimulator) {
        emit openSimulatorRequested();
        accept();
        return;
    }
    if (act == ActPrivacy) {
        emit togglePrivacyRequested();
        accept();
        return;
    }
    if (act == ActTheme) {
        emit toggleThemeRequested();
        accept();
        return;
    }
    if (act == ActSymbol) {
        emit focusSymbolRequested(item->data(Qt::UserRole + 1).toString());
        accept();
        return;
    }
    if (act == ActQuickTx) {
        const QString raw = item->data(Qt::UserRole + 1).toString();
        static const QRegularExpression re(QStringLiteral("^\\s*([+-]?)\\s*(\\d+)\\s+(.+?)\\s*$"));
        const QRegularExpressionMatch m = re.match(raw);
        if (!m.hasMatch()) {
            return;
        }
        const QList<Account> accounts = m_context.accounts().findAll();
        if (accounts.isEmpty()) {
            QMessageBox::information(this, QStringLiteral("Aucun compte"),
                                     QStringLiteral("Créez d'abord un compte pour enregistrer une opération."));
            return;
        }

        Transaction tx;
        tx.accountId = accounts.first().id;
        tx.kind = (m.captured(1) == QStringLiteral("+")) ? TransactionKind::Income : TransactionKind::Expense;
        tx.amount = m.captured(2).toLongLong();
        tx.date = QDate::currentDate();
        tx.description = m.captured(3).trimmed();

        tx.categoryId = m_context.settings().matchCategoryForDescription(tx.description);
        const QList<Category> cats = m_context.categories().findAll();
        if (tx.categoryId == 0) {
            for (const Category &c : cats) {
                if (tx.description.contains(c.name, Qt::CaseInsensitive)) {
                    tx.categoryId = c.id;
                    break;
                }
            }
        }
        if (tx.categoryId == 0 && !cats.isEmpty()) {
            tx.categoryId = cats.first().id;
        }

        if (m_context.transactions().add(tx)) {
            m_context.pushNotification(QStringLiteral("Saisie rapide"),
                                       QStringLiteral("%1 (%2) ajouté.")
                                           .arg(tx.description, AppInfo::formatAmount(tx.amount)),
                                       false);
            accept();
        } else {
            QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.transactions().lastError());
        }
    }
}
