/**
 * @file AccountView.cpp
 * @brief Implémentation de la vue des comptes en cartes bancaires avec delegate personnalisé (F2).
 * @author Groupe 08
 */

#include "views/AccountView.h"

#include "qtmodels/AccountListModel.h"
#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/SettingsService.h"
#include "utils/AppInfo.h"
#include "views/AccountDialog.h"
#include "views/TransferDialog.h"
#include "views/UiIcons.h"

#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QListView>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QStyledItemDelegate>
#include <QVBoxLayout>
#include <QVariant>

namespace {

QString accountTypeBadge(AccountType type)
{
    switch (type) {
    case AccountType::Bank:
        return QStringLiteral("Banque");
    case AccountType::MobileMoney:
        return QStringLiteral("Mobile Money");
    case AccountType::Savings:
        return QStringLiteral("Épargne");
    case AccountType::Wallet:
        return QStringLiteral("Portefeuille");
    case AccountType::Other:
        return QStringLiteral("Autre");
    }
    return QStringLiteral("Autre");
}

/**
 * @brief Delegate Qt peignant chaque compte sous forme de carte bancaire épurée,
 *        tout en conservant le glisser-déposer natif de AccountListModel.
 */
class AccountCardDelegate : public QStyledItemDelegate
{
public:
    AccountCardDelegate(const AccountListModel &model,
                        const SettingsService &settings,
                        QObject *parent = nullptr)
        : QStyledItemDelegate(parent)
        , m_model(model)
        , m_settings(settings)
    {
    }

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        Q_UNUSED(option)
        Q_UNUSED(index)
        return QSize(320, 86);
    }

    void paint(QPainter *painter,
               const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);

        const Account acc = m_model.accountAt(index.row());
        const qint64 balance = qMax<qint64>(0, m_model.balanceAt(index.row()));
        const bool dark = (m_settings.themeMode() == ThemeMode::Dark);
        const bool selected = (option.state & QStyle::State_Selected);
        const bool hovered = (option.state & QStyle::State_MouseOver);

        const QRectF cardRect = QRectF(option.rect).adjusted(2, 5, -2, -5);
        const QColor accent(acc.color.isEmpty() ? QStringLiteral("#11130C") : acc.color);
        const QColor cardBg = dark
                                  ? (selected ? QColor(QStringLiteral("#222813"))
                                              : (hovered ? QColor(QStringLiteral("#1C2016"))
                                                         : QColor(QStringLiteral("#141611"))))
                                  : (selected ? QColor(QStringLiteral("#F7FCE0"))
                                              : (hovered ? QColor(QStringLiteral("#F5F6F0"))
                                                         : QColor(QStringLiteral("#FFFFFF"))));
        const QColor borderCol = selected
                                     ? QColor(dark ? QStringLiteral("#E2FA3A") : QStringLiteral("#11130C"))
                                     : QColor(dark ? QStringLiteral("#262B20") : QColor(QStringLiteral("#DCDED3")));
        const QColor titleCol = dark ? QColor(QStringLiteral("#F3F5EE")) : QColor(QStringLiteral("#11130C"));
        const QColor mutedCol = dark ? QColor(QStringLiteral("#8E9481")) : QColor(QStringLiteral("#6F7563"));

        // Fond et bordure arrondie de la carte
        painter->setPen(QPen(borderCol, selected ? 1.8 : 1.0));
        painter->setBrush(cardBg);
        painter->drawRoundedRect(cardRect, 12, 12);

        // Bandeau d'accent coloré sur le bord gauche
        const QRectF stripeRect(cardRect.left() + 10, cardRect.top() + 14, 5, cardRect.height() - 28);
        painter->setPen(Qt::NoPen);
        painter->setBrush(accent.isValid() ? accent : QColor(QStringLiteral("#0D9488")));
        painter->drawRoundedRect(stripeRect, 2.5, 2.5);

        // Poignée discrète de glisser-déposer (6 points)
        painter->setBrush(mutedCol);
        for (int r = 0; r < 3; ++r) {
            const qreal yDot = cardRect.center().y() - 7 + r * 6;
            painter->drawEllipse(QPointF(cardRect.left() + 26, yDot), 1.4, 1.4);
            painter->drawEllipse(QPointF(cardRect.left() + 31, yDot), 1.4, 1.4);
        }

        // Nom du compte (gauche haut)
        QFont nameFont = option.font;
        nameFont.setPointSize(11);
        nameFont.setBold(true);
        painter->setFont(nameFont);
        painter->setPen(titleCol);
        const QRectF nameRect(cardRect.left() + 46, cardRect.top() + 12, cardRect.width() * 0.52, 24);
        painter->drawText(nameRect, Qt::AlignLeft | Qt::AlignVCenter, acc.name);

        // Badge type de compte + solde initial (gauche bas)
        QFont metaFont = option.font;
        metaFont.setPointSize(9);
        painter->setFont(metaFont);
        const QString badgeText = accountTypeBadge(acc.type);
        const QFontMetrics fm(metaFont);
        const int pillW = fm.horizontalAdvance(badgeText) + 16;
        const QRectF pillRect(cardRect.left() + 46, cardRect.top() + 40, pillW, 20);
        painter->setPen(Qt::NoPen);
        painter->setBrush(dark ? QColor(QStringLiteral("#1E293B")) : QColor(QStringLiteral("#F4F4F5")));
        painter->drawRoundedRect(pillRect, 6, 6);
        painter->setPen(mutedCol);
        painter->drawText(pillRect, Qt::AlignCenter, badgeText);

        const QString initInfo = QStringLiteral("Initial : %1")
                                     .arg(AppInfo::formatAmount(acc.initialBalance, acc.currency));
        const QRectF initRect(pillRect.right() + 10, cardRect.top() + 40, cardRect.width() * 0.4, 20);
        painter->drawText(initRect, Qt::AlignLeft | Qt::AlignVCenter, initInfo);

        // Solde actuel aligné à droite en grand format
        QFont balFont = option.font;
        balFont.setPointSize(13);
        balFont.setBold(true);
        painter->setFont(balFont);
        const QColor balCol = (balance < 0)
                                  ? QColor(dark ? QStringLiteral("#F87171") : QStringLiteral("#DC2626"))
                                  : (dark ? QColor(QStringLiteral("#34D399")) : QColor(QStringLiteral("#059669")));
        painter->setPen(balCol);
        const QRectF balRect(cardRect.left() + cardRect.width() * 0.55,
                             cardRect.top() + 14,
                             cardRect.width() * 0.45 - 18,
                             28);
        painter->drawText(balRect, Qt::AlignRight | Qt::AlignVCenter,
                          AppInfo::formatAmount(balance, acc.currency));

        painter->setFont(metaFont);
        painter->setPen(mutedCol);
        const QRectF curRect(balRect.left(), cardRect.top() + 42, balRect.width(), 18);
        painter->drawText(curRect, Qt::AlignRight | Qt::AlignVCenter,
                          QStringLiteral("Solde courant (%1)").arg(acc.currency));

        painter->restore();
    }

private:
    const AccountListModel &m_model;
    const SettingsService &m_settings;
};

} // namespace

AccountView::AccountView(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(14);

    // --- En-tête de page avec bouton de création bien visible ---
    auto *headerRow = new QHBoxLayout();
    auto *titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    auto *title = new QLabel(QStringLiteral("Comptes"), this);
    title->setProperty("pageTitle", true);
    auto *subtitle = new QLabel(QStringLiteral("Créez, modifiez, supprimez et réorganisez tous vos comptes financiers."), this);
    subtitle->setProperty("pageSubtitle", true);
    titleCol->addWidget(title);
    titleCol->addWidget(subtitle);

    auto *transferBtn = new QPushButton(QStringLiteral("  Transférer"), this);
    transferBtn->setIcon(UiIcons::icon(UiIcons::Kind::Transfer, QColor(QStringLiteral("#2563EB")), 16));
    transferBtn->setCursor(Qt::PointingHandCursor);
    transferBtn->setToolTip(QStringLiteral("Effectuer un virement immédiat ou automatique entre deux comptes"));
    connect(transferBtn, &QPushButton::clicked, this, [this]() {
        const QModelIndex idx = m_listView->currentIndex();
        const int srcId = idx.isValid() ? m_model->accountAt(idx.row()).id : 0;
        TransferDialog dlg(m_context, this, srcId);
        dlg.exec();
    });

    auto *addBtn = new QPushButton(QStringLiteral("  Nouveau compte"), this);
    addBtn->setProperty("primary", true);
    addBtn->setIcon(UiIcons::icon(UiIcons::Kind::Plus, QColor(Qt::white), 16));
    addBtn->setCursor(Qt::PointingHandCursor);

    headerRow->addLayout(titleCol, 1);
    headerRow->addWidget(transferBtn);
    headerRow->addWidget(addBtn);

    // --- Carte récapitulative du patrimoine consolidé ---
    auto *heroCard = new QFrame(this);
    heroCard->setProperty("heroCard", true);
    auto *heroRow = new QHBoxLayout(heroCard);
    heroRow->setContentsMargins(20, 16, 20, 16);

    auto *heroCol = new QVBoxLayout();
    heroCol->setSpacing(3);
    auto *heroLbl = new QLabel(QStringLiteral("PATRIMOINE TOTAL DES COMPTES"), heroCard);
    heroLbl->setProperty("heroLabel", true);
    m_totalLabel = new QLabel(QStringLiteral("0 XOF"), heroCard);
    m_totalLabel->setProperty("heroValue", true);
    m_countLabel = new QLabel(QStringLiteral("0 compte"), heroCard);
    m_countLabel->setProperty("heroSub", true);
    heroCol->addWidget(heroLbl);
    heroCol->addWidget(m_totalLabel);
    heroCol->addWidget(m_countLabel);
    heroRow->addLayout(heroCol, 1);

    // --- Barre d'actions sur le compte sélectionné ---
    auto *actionsRow = new QHBoxLayout();
    actionsRow->setSpacing(8);

    m_editBtn = new QPushButton(QStringLiteral("Modifier"), this);
    m_editBtn->setCursor(Qt::PointingHandCursor);
    m_editBtn->setToolTip(QStringLiteral("Modifier le compte selectionne"));
    m_deleteBtn = new QPushButton(QStringLiteral("Supprimer"), this);
    m_deleteBtn->setProperty("danger", true);
    m_deleteBtn->setCursor(Qt::PointingHandCursor);
    m_deleteBtn->setToolTip(QStringLiteral("Supprimer le compte selectionne"));
    m_upBtn = new QPushButton(QStringLiteral("Monter"), this);
    m_upBtn->setCursor(Qt::PointingHandCursor);
    m_upBtn->setToolTip(QStringLiteral("Monter ce compte dans la liste"));
    m_downBtn = new QPushButton(QStringLiteral("Descendre"), this);
    m_downBtn->setCursor(Qt::PointingHandCursor);
    m_downBtn->setToolTip(QStringLiteral("Descendre ce compte dans la liste"));

    auto *hint = new QLabel(QStringLiteral("Glissez-déposez une carte ou utilisez Monter / Descendre."), this);
    hint->setProperty("muted", true);

    actionsRow->addWidget(m_editBtn);
    actionsRow->addWidget(m_deleteBtn);
    actionsRow->addWidget(m_upBtn);
    actionsRow->addWidget(m_downBtn);
    actionsRow->addStretch();
    actionsRow->addWidget(hint);

    // --- État vide ergonomique ---
    m_emptyState = new QFrame(this);
    m_emptyState->setProperty("card", true);
    auto *emptyLayout = new QVBoxLayout(m_emptyState);
    emptyLayout->setContentsMargins(24, 28, 24, 28);
    emptyLayout->setAlignment(Qt::AlignCenter);
    auto *emptyTitle = new QLabel(QStringLiteral("Aucun compte enregistré"), m_emptyState);
    emptyTitle->setProperty("sectionTitle", true);
    emptyTitle->setAlignment(Qt::AlignCenter);
    auto *emptyDesc = new QLabel(
        QStringLiteral("Ajoutez vos comptes (Banque, Mobile Money, Épargne, Portefeuille) pour suivre votre solde en temps réel."),
        m_emptyState);
    emptyDesc->setProperty("muted", true);
    emptyDesc->setAlignment(Qt::AlignCenter);
    auto *emptyAddBtn = new QPushButton(QStringLiteral("+ Créer mon premier compte"), m_emptyState);
    emptyAddBtn->setProperty("primary", true);
    emptyAddBtn->setCursor(Qt::PointingHandCursor);
    emptyLayout->addWidget(emptyTitle);
    emptyLayout->addWidget(emptyDesc);
    emptyLayout->addSpacing(8);
    emptyLayout->addWidget(emptyAddBtn, 0, Qt::AlignCenter);

    // --- Liste de cartes bancaires avec drag-and-drop natif ---
    m_model = new AccountListModel(m_context, this);
    m_listView = new QListView(this);
    m_listView->setObjectName(QStringLiteral("accountCardsList"));
    m_listView->setModel(m_model);
    m_listView->setItemDelegate(new AccountCardDelegate(*m_model, m_context.settings(), m_listView));
    m_listView->setMouseTracking(true);
    m_listView->viewport()->setMouseTracking(true);
    m_listView->setCursor(Qt::PointingHandCursor);
    m_listView->setDragEnabled(true);
    m_listView->setAcceptDrops(true);
    m_listView->setDropIndicatorShown(true);
    m_listView->setDragDropMode(QAbstractItemView::InternalMove);
    m_listView->setSpacing(2);

    layout->addLayout(headerRow);
    layout->addWidget(heroCard);
    layout->addLayout(actionsRow);
    layout->addWidget(m_emptyState);
    layout->addWidget(m_listView, 1);

    connect(addBtn, &QPushButton::clicked, this, &AccountView::onAdd);
    connect(emptyAddBtn, &QPushButton::clicked, this, &AccountView::onAdd);
    connect(m_editBtn, &QPushButton::clicked, this, &AccountView::onEdit);
    connect(m_deleteBtn, &QPushButton::clicked, this, &AccountView::onDelete);
    connect(m_upBtn, &QPushButton::clicked, this, &AccountView::onMoveUp);
    connect(m_downBtn, &QPushButton::clicked, this, &AccountView::onMoveDown);
    connect(m_listView, &QListView::doubleClicked, this, &AccountView::onEdit);
    connect(m_listView->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &AccountView::updateSummaryAndButtons);
    connect(&m_context.accounts(), &AccountService::accountsChanged,
            this, &AccountView::updateSummaryAndButtons);
    connect(&m_context, &AppContext::dataReset,
            this, &AccountView::updateSummaryAndButtons);
    connect(&m_context.settings(), &SettingsService::themeModeChanged,
            this, [this]() { m_listView->viewport()->update(); });

    updateSummaryAndButtons();
}

void AccountView::onAdd()
{
    AccountDialog dlg(Account(), this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    Account acc = dlg.result();
    if (!m_context.accounts().create(acc)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.accounts().lastError());
    }
}

void AccountView::onEdit()
{
    const QModelIndex idx = m_listView->currentIndex();
    if (!idx.isValid()) {
        return;
    }

    AccountDialog dlg(m_model->accountAt(idx.row()), this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    if (!m_context.accounts().update(dlg.result())) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.accounts().lastError());
    }
}

void AccountView::onDelete()
{
    const QModelIndex idx = m_listView->currentIndex();
    if (!idx.isValid()) {
        return;
    }

    const Account acc = m_model->accountAt(idx.row());
    // Confirmation systématique avant suppression du compte
    const auto confirm = QMessageBox::question(
        this,
        QStringLiteral("Supprimer le compte"),
        QStringLiteral("Voulez-vous supprimer le compte '%1' ?").arg(acc.name));
    if (confirm != QMessageBox::Yes) {
        return;
    }

    if (m_context.accounts().remove(acc.id, false)) {
        return;
    }

    // Si des transactions sont encore liées, propose la suppression en cascade explicite
    const auto cascadeReply = QMessageBox::warning(
        this,
        QStringLiteral("Transactions liées"),
        QStringLiteral("%1\n\nSupprimer quand même '%2' et toutes ses transactions ?")
            .arg(m_context.accounts().lastError(), acc.name),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);
    if (cascadeReply != QMessageBox::Yes) {
        return;
    }

    if (!m_context.accounts().remove(acc.id, true)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.accounts().lastError());
    }
}

void AccountView::onMoveUp()
{
    const QModelIndex idx = m_listView->currentIndex();
    if (!idx.isValid() || idx.row() <= 0) {
        return;
    }
    const int targetRow = idx.row() - 1;
    if (m_model->moveRows(QModelIndex(), idx.row(), 1, QModelIndex(), targetRow)) {
        m_listView->setCurrentIndex(m_model->index(targetRow, 0));
    }
}

void AccountView::onMoveDown()
{
    const QModelIndex idx = m_listView->currentIndex();
    if (!idx.isValid() || idx.row() >= m_model->rowCount() - 1) {
        return;
    }
    const int targetRow = idx.row() + 1;
    if (m_model->moveRows(QModelIndex(), idx.row(), 1, QModelIndex(), targetRow + 1)) {
        m_listView->setCurrentIndex(m_model->index(targetRow, 0));
    }
}

void AccountView::updateSummaryAndButtons()
{
    const int count = m_model->rowCount();
    m_totalLabel->setText(AppInfo::formatAmount(m_context.accounts().totalBalance()));
    m_countLabel->setText(QStringLiteral("%1 compte(s) configuré(s) - Double-cliquez sur une carte pour modifier").arg(count));

    const bool empty = (count == 0);
    m_emptyState->setVisible(empty);
    m_listView->setVisible(!empty);

    const QModelIndex current = m_listView->currentIndex();
    const bool hasSelection = current.isValid();
    m_editBtn->setEnabled(hasSelection);
    m_deleteBtn->setEnabled(hasSelection);
    m_upBtn->setEnabled(hasSelection && current.row() > 0);
    m_downBtn->setEnabled(hasSelection && current.row() < count - 1);
}
