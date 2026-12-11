/**
 * @file CommandPaletteDialog.cpp
 * @brief Implémentation visuelle par cartes de la palette Ctrl+K avec bouton Fermer.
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
#include "views/UiIcons.h"

#include <QButtonGroup>
#include <QDate>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QRegularExpression>
#include <QStyledItemDelegate>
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
    ActQuickTx,
    ActResetData,
    ActDangerZone
};

/**
 * @brief Rôles de données Qt utilisés par les cartes de résultats de la palette.
 */
enum PaletteRoles
{
    RoleAction = Qt::UserRole,
    RolePayload = Qt::UserRole + 1,
    RoleSubtitle = Qt::UserRole + 2,
    RoleBadge = Qt::UserRole + 3,
    RoleIconKind = Qt::UserRole + 4,
    RoleAccentHex = Qt::UserRole + 5
};

/**
 * @brief Délégué peignant chaque résultat de recherche sous forme de carte visuelle lisible.
 */
class PaletteItemDelegate : public QStyledItemDelegate
{
public:
    explicit PaletteItemDelegate(const SettingsService &settings, QObject *parent = nullptr)
        : QStyledItemDelegate(parent)
        , m_settings(settings)
    {
    }

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        Q_UNUSED(option)
        Q_UNUSED(index)
        return QSize(0, 56);
    }

    void paint(QPainter *painter,
               const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);

        const bool dark = (m_settings.themeMode() == ThemeMode::Dark);
        const bool selected = (option.state & QStyle::State_Selected);
        const bool hovered = (option.state & QStyle::State_MouseOver);

        const QRectF card = QRectF(option.rect).adjusted(4, 3, -4, -3);
        const QColor fill = selected
                                ? (dark ? QColor(QStringLiteral("#262D13")) : QColor(QStringLiteral("#EFF8B8")))
                                : (hovered
                                       ? (dark ? QColor(QStringLiteral("#1D2118")) : QColor(QStringLiteral("#F5F6F0")))
                                       : (dark ? QColor(QStringLiteral("#141611")) : QColor(QStringLiteral("#FFFFFF"))));
        const QColor stroke = selected
                                  ? (dark ? QColor(QStringLiteral("#E2FA3A")) : QColor(QStringLiteral("#11130C")))
                                  : (dark ? QColor(QStringLiteral("#262B20")) : QColor(QStringLiteral("#DCDED3")));

        painter->setBrush(fill);
        painter->setPen(QPen(stroke, selected ? 1.5 : 1.0));
        painter->drawRoundedRect(card, 10.0, 10.0);

        // Badge icone gauche
        const QString accentHex = index.data(RoleAccentHex).toString();
        const QColor badgeBg = accentHex.isEmpty() ? QColor(QStringLiteral("#11130C")) : QColor(accentHex);
        const QRectF iconBox(card.left() + 10, card.center().y() - 16, 32, 32);
        painter->setBrush(badgeBg);
        painter->setPen(Qt::NoPen);
        painter->drawRoundedRect(iconBox, 8.0, 8.0);

        const auto iconKind = static_cast<UiIcons::Kind>(index.data(RoleIconKind).toInt());
        const QColor glyphCol = (badgeBg.lightness() > 160)
                                    ? QColor(QStringLiteral("#0E1102"))
                                    : QColor(QStringLiteral("#F3F5EE"));
        const QPixmap pix = UiIcons::icon(iconKind, glyphCol, 17).pixmap(17, 17);
        painter->drawPixmap(QRectF(iconBox.center().x() - 8.5, iconBox.center().y() - 8.5, 17, 17), pix, pix.rect());

        // Badge type a droite
        const QString badgeTxt = index.data(RoleBadge).toString();
        const QRectF tagRect(card.right() - 96, card.center().y() - 11, 84, 22);
        painter->setBrush(dark ? QColor(QStringLiteral("#1D2018")) : QColor(QStringLiteral("#E5E6DD")));
        painter->setPen(Qt::NoPen);
        painter->drawRoundedRect(tagRect, 6.0, 6.0);

        QFont tagFont(QStringLiteral("IBM Plex Mono"), 8, QFont::Bold);
        painter->setFont(tagFont);
        painter->setPen(dark ? QColor(QStringLiteral("#E2FA3A")) : QColor(QStringLiteral("#11130C")));
        painter->drawText(tagRect, Qt::AlignCenter, badgeTxt);

        // Titre + Sous-titre
        const qreal textX = iconBox.right() + 12;
        const qreal textW = tagRect.left() - textX - 10;

        QFont titleFont(QStringLiteral("Outfit"), 10, QFont::Bold);
        painter->setFont(titleFont);
        painter->setPen(dark ? QColor(QStringLiteral("#F3F5EE")) : QColor(QStringLiteral("#11130C")));
        painter->drawText(QRectF(textX, card.top() + 6, textW, 20),
                          Qt::AlignLeft | Qt::AlignVCenter,
                          index.data(Qt::DisplayRole).toString());

        QFont subFont(QStringLiteral("DM Sans"), 9);
        painter->setFont(subFont);
        painter->setPen(dark ? QColor(QStringLiteral("#9EA999")) : QColor(QStringLiteral("#5B6050")));
        painter->drawText(QRectF(textX, card.top() + 25, textW, 18),
                          Qt::AlignLeft | Qt::AlignVCenter,
                          index.data(RoleSubtitle).toString());

        painter->restore();
    }

private:
    const SettingsService &m_settings;
};

} // namespace

CommandPaletteDialog::CommandPaletteDialog(AppContext &context, QWidget *parent)
    : QDialog(parent)
    , m_context(context)
{
    setWindowTitle(QStringLiteral("Recherche & Palette de commandes"));
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setMinimumSize(600, 460);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(10);

    // En-tete avec titre + bouton Sortir explicite
    auto *headRow = new QHBoxLayout();
    auto *title = new QLabel(QStringLiteral("Recherche visuelle & Commandes rapides"), this);
    title->setProperty("sectionTitle", true);
    auto *closeBtn = new QPushButton(QStringLiteral("Fermer (Échap)"), this);
    closeBtn->setCursor(Qt::PointingHandCursor);
    closeBtn->setToolTip(QStringLiteral("Fermer et revenir à l'application"));
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);
    headRow->addWidget(title, 1);
    headRow->addWidget(closeBtn);

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(QStringLiteral("Rechercher un écran, Bitcoin, Sonatel, ou taper -4500 transport..."));

    // Filtres visuels par categorie
    auto *scopeRow = new QHBoxLayout();
    scopeRow->setSpacing(6);
    m_scopeGroup = new QButtonGroup(this);
    m_scopeGroup->setExclusive(true);
    const QStringList scopes = {
        QStringLiteral("Tout afficher"),
        QStringLiteral("Écrans"),
        QStringLiteral("Marchés & Crypto"),
        QStringLiteral("Actions rapides")
    };
    for (int i = 0; i < scopes.size(); ++i) {
        auto *btn = new QPushButton(scopes.at(i), this);
        btn->setCheckable(true);
        btn->setProperty("segment", true);
        btn->setCursor(Qt::PointingHandCursor);
        if (i == 0) {
            btn->setChecked(true);
        }
        m_scopeGroup->addButton(btn, i);
        scopeRow->addWidget(btn);
    }
    scopeRow->addStretch();

    m_resultsList = new QListWidget(this);
    m_resultsList->setMouseTracking(true);
    m_resultsList->setItemDelegate(new PaletteItemDelegate(m_context.settings(), m_resultsList));
    m_resultsList->setStyleSheet(QStringLiteral("background: transparent; border: none;"));
    m_resultsList->setMinimumHeight(300);

    layout->addLayout(headRow);
    layout->addWidget(m_searchEdit);
    layout->addLayout(scopeRow);
    layout->addWidget(m_resultsList, 1);

    connect(m_searchEdit, &QLineEdit::textChanged, this, &CommandPaletteDialog::rebuildResults);
    connect(m_scopeGroup, qOverload<int>(&QButtonGroup::buttonClicked), this, &CommandPaletteDialog::rebuildResults);
    connect(m_resultsList, &QListWidget::itemActivated, this, &CommandPaletteDialog::executeItem);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, [this]() {
        if (m_resultsList->currentItem() != nullptr) {
            executeItem(m_resultsList->currentItem());
        } else if (m_resultsList->count() > 0) {
            executeItem(m_resultsList->item(0));
        }
    });

    rebuildResults();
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
        *summaryOut = QStringLiteral("Créer %1 : %2 (%3)")
                            .arg(kind == TransactionKind::Income ? QStringLiteral("Revenu") : QStringLiteral("Dépense"),
                                 AppInfo::formatAmount(amount),
                                 desc);
    }
    return true;
}

void CommandPaletteDialog::rebuildResults()
{
    m_resultsList->clear();
    const QString clean = m_searchEdit->text().trimmed();
    const int scope = (m_scopeGroup != nullptr) ? m_scopeGroup->checkedId() : 0;

    auto appendCard = [this](const QString &title,
                             const QString &subtitle,
                             const QString &badge,
                             UiIcons::Kind icon,
                             const QString &accentHex,
                             int actType,
                             const QVariant &payload) {
        auto *item = new QListWidgetItem(title, m_resultsList);
        item->setData(RoleAction, actType);
        item->setData(RolePayload, payload);
        item->setData(RoleSubtitle, subtitle);
        item->setData(RoleBadge, badge);
        item->setData(RoleIconKind, static_cast<int>(icon));
        item->setData(RoleAccentHex, accentHex);
    };

    QString quickLabel;
    if (tryQuickAddTransaction(clean, &quickLabel)) {
        appendCard(quickLabel,
                   QStringLiteral("Appuyez sur Entrée pour enregistrer instantanément"),
                   QStringLiteral("SAISIE"),
                   UiIcons::Kind::Plus,
                   QStringLiteral("#D4F026"),
                   ActQuickTx,
                   clean);
    }

    if (scope == 0 || scope == 1) {
        /** @brief Description d'un écran indexé dans la palette. */
        struct PageEntry { int idx; QString title; QString sub; UiIcons::Kind ico; };
        const QList<PageEntry> pages = {
            {0, QStringLiteral("Tableau de bord"), QStringLiteral("Solde consolidé, Reste à vivre & Heatmap GitHub"), UiIcons::Kind::Dashboard},
            {1, QStringLiteral("Opérations & Transactions"), QStringLiteral("Rechercher, filtrer par semaine et gérer vos écritures"), UiIcons::Kind::Transactions},
            {2, QStringLiteral("Comptes & Wallets"), QStringLiteral("Banque, Mobile Money, Épargne et soldes réels"), UiIcons::Kind::Accounts},
            {3, QStringLiteral("Catégories & Règles Glisser-Déposer"), QStringLiteral("Configurer les règles automatiques par mot-clé"), UiIcons::Kind::Categories},
            {4, QStringLiteral("Budgets & Tirelires Actives"), QStringLiteral("Plafonds mensuels et objectifs d'épargne"), UiIcons::Kind::Budgets},
            {5, QStringLiteral("Échéances & Radar Abonnements"), QStringLiteral("Coût annuel et génération automatique"), UiIcons::Kind::Recurring},
            {6, QStringLiteral("Dettes & Optimiseur"), QStringLiteral("Stratégie Boule de neige vs Échéance urgente"), UiIcons::Kind::Debts},
            {7, QStringLiteral("Analyses, Sankey & FIRE"), QStringLiteral("Flux des revenus, graphiques et projection patrimoine"), UiIcons::Kind::Charts},
            {8, QStringLiteral("Bourse, BRVM & Pôle Crypto"), QStringLiteral("Cours live, convertisseur XOF et alertes de prix"), UiIcons::Kind::Stocks}
        };
        for (const PageEntry &p : pages) {
            if (clean.isEmpty()
                || p.title.contains(clean, Qt::CaseInsensitive)
                || p.sub.contains(clean, Qt::CaseInsensitive)) {
                appendCard(p.title, p.sub, QStringLiteral("ÉCRAN"), p.ico, QStringLiteral("#11130C"), ActPage, p.idx);
            }
        }
    }

    if (scope == 0 || scope == 3) {
        /**
         * @brief Entrée d'action rapide exécutable depuis la palette (outil, thème ou danger).
         */
        struct ActEntry { QString title; QString sub; QString badge; UiIcons::Kind ico; int act; QString accent; };
        const QList<ActEntry> acts = {
            {QStringLiteral("Simulateur Trading, Paiement & Investissement"),
             QStringLiteral("Portefeuille virtuel 1 000 000 XOF aux cours du marché"),
             QStringLiteral("OUTIL"), UiIcons::Kind::Simulator, ActSimulator, QStringLiteral("#D4F026")},
            {QStringLiteral("Mode Discret (Ctrl+H)"),
             QStringLiteral("Flouter ou afficher les montants sensibles"),
             QStringLiteral("PRIVÉ"), UiIcons::Kind::Eye, ActPrivacy, QStringLiteral("#D4F026")},
            {QStringLiteral("Basculer Thème Clair / Sombre (Ctrl+T)"),
             QStringLiteral("Passage Volt Chartreuse avec transition radiale"),
             QStringLiteral("THÈME"), UiIcons::Kind::Moon, ActTheme, QStringLiteral("#D4F026")},
            {QStringLiteral("Zone de danger (Actions destructrices)"),
             QStringLiteral("Ouvrir les paramètres critiques : réinitialisation, démo, PIN et règles"),
             QStringLiteral("DANGER"), UiIcons::Kind::Settings, ActDangerZone, QStringLiteral("#DC2626")},
            {QStringLiteral("Réinitialiser toutes les données"),
             QStringLiteral("Effacer définitivement comptes, opérations, budgets et dettes"),
             QStringLiteral("DANGER"), UiIcons::Kind::Trash, ActResetData, QStringLiteral("#DC2626")}
        };
        for (const ActEntry &a : acts) {
            if (clean.isEmpty()
                || a.title.contains(clean, Qt::CaseInsensitive)
                || a.sub.contains(clean, Qt::CaseInsensitive)) {
                appendCard(a.title, a.sub, a.badge, a.ico, a.accent, a.act, QVariant());
            }
        }
    }

    if (scope == 0 || scope == 2) {
        for (const MarketAsset &cat : StockService::marketCatalog()) {
            const QString sub = QStringLiteral("%1 | Devise de référence : %2").arg(cat.market, cat.currency);
            if (clean.isEmpty()
                || cat.name.contains(clean, Qt::CaseInsensitive)
                || cat.symbol.contains(clean, Qt::CaseInsensitive)
                || cat.market.contains(clean, Qt::CaseInsensitive)) {
                const bool isCrypto = cat.market.startsWith(QStringLiteral("Crypto"));
                const QString col = isCrypto ? QStringLiteral("#F59E0B")
                                             : (cat.market == QStringLiteral("BRVM") ? QStringLiteral("#15803D") : QStringLiteral("#2563EB"));
                const QString badge = isCrypto ? QStringLiteral("CRYPTO") : cat.market.toUpper();
                appendCard(QStringLiteral("%1 (%2)").arg(cat.name, cat.symbol),
                           sub,
                           badge,
                           UiIcons::Kind::Stocks,
                           col,
                           ActSymbol,
                           cat.symbol);
            }
        }
    }

    if (m_resultsList->count() > 0) {
        m_resultsList->setCurrentRow(0);
    }
}

void CommandPaletteDialog::executeItem(QListWidgetItem *item)
{
    if (item == nullptr) {
        return;
    }
    const int act = item->data(RoleAction).toInt();
    if (act == ActPage) {
        emit navigateRequested(item->data(RolePayload).toInt());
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
    if (act == ActResetData) {
        emit resetDataRequested();
        accept();
        return;
    }
    if (act == ActDangerZone) {
        emit openDangerZoneRequested();
        accept();
        return;
    }
    if (act == ActSymbol) {
        emit focusSymbolRequested(item->data(RolePayload).toString());
        accept();
        return;
    }
    if (act == ActQuickTx) {
        const QString raw = item->data(RolePayload).toString();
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

        qint64 available = 0;
        if (tx.kind == TransactionKind::Expense && !m_context.accounts().canAfford(tx.accountId, tx.amount, 0, &available)) {
            QMessageBox::warning(
                this,
                QStringLiteral("Solde insuffisant"),
                QStringLiteral("Solde disponible insuffisant sur %1 (%2). Un compte ne peut pas être négatif.")
                    .arg(accounts.first().name, AppInfo::formatAmount(available)));
            return;
        }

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
