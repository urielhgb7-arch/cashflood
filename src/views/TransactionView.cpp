/**
 * @file TransactionView.cpp
 * @brief Implémentation soignée de la vue des transactions en cartes bordées avec regroupement animé (F1, F5).
 * @author Groupe 08
 */

#include "views/TransactionView.h"

#include "models/Account.h"
#include "models/Category.h"
#include "models/Transaction.h"
#include "qtmodels/TransactionFilterProxyModel.h"
#include "qtmodels/TransactionTableModel.h"
#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/CategoryService.h"
#include "services/TransactionService.h"
#include "utils/AppInfo.h"
#include "views/AnimatedGroupCard.h"
#include "views/FilterBar.h"
#include "views/TransactionDialog.h"
#include "views/TransferDialog.h"
#include "views/UiIcons.h"

#include <QButtonGroup>
#include <QEvent>
#include <QFrame>
#include <QHash>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QStyle>
#include <QTableView>
#include <QVBoxLayout>
#include <QVariant>
#include <functional>

namespace {

/**
 * @brief Ligne cliquable à l'intérieur d'un groupe animé de transactions.
 */
class GroupedTxRowWidget : public QFrame
{
public:
    GroupedTxRowWidget(int txId,
                       const Transaction &tx,
                       const QString &catName,
                       const QColor &catColor,
                       const QString &accName,
                       const QString &currency,
                       std::function<void(int)> onClick,
                       std::function<void(int)> onDoubleClick,
                       QWidget *parent = nullptr)
        : QFrame(parent)
        , m_txId(txId)
        , m_onClick(std::move(onClick))
        , m_onDoubleClick(std::move(onDoubleClick))
    {
        setProperty("groupRow", true);
        setProperty("selected", false);
        setCursor(Qt::PointingHandCursor);
        setToolTip(QStringLiteral("Cliquer pour sélectionner, double-cliquer pour modifier"));

        auto *lay = new QHBoxLayout(this);
        lay->setContentsMargins(14, 9, 14, 9);
        lay->setSpacing(10);

        auto *dateLbl = new QLabel(tx.date.toString(QStringLiteral("dd/MM/yyyy")), this);
        dateLbl->setProperty("mono", true);
        dateLbl->setProperty("muted", true);
        dateLbl->setFixedWidth(86);

        const QString titleText = tx.description.trimmed().isEmpty() ? catName : tx.description;
        auto *descLbl = new QLabel(titleText, this);
        descLbl->setStyleSheet(QStringLiteral("background: transparent; font-weight: 600;"));

        auto *catPill = new QFrame(this);
        catPill->setStyleSheet(
            QStringLiteral("background-color: rgba(%1, %2, %3, 28); border: 1px solid %4; border-radius: 999px;")
                .arg(catColor.red())
                .arg(catColor.green())
                .arg(catColor.blue())
                .arg(catColor.name()));
        auto *catLay = new QHBoxLayout(catPill);
        catLay->setContentsMargins(9, 3, 9, 3);
        catLay->setSpacing(6);
        auto *dot = new QFrame(catPill);
        dot->setFixedSize(8, 8);
        dot->setStyleSheet(QStringLiteral("background-color: %1; border-radius: 4px; border: none;").arg(catColor.name()));
        auto *catLbl = new QLabel(tx.isTransfer ? QStringLiteral("Virement") : catName, catPill);
        catLbl->setStyleSheet(QStringLiteral("background: transparent; border: none; font-size: 11px; font-weight: 700;"));
        catLay->addWidget(dot);
        catLay->addWidget(catLbl);

        auto *accLbl = new QLabel(accName, this);
        accLbl->setProperty("muted", true);
        accLbl->setMinimumWidth(115);

        const QString formatted = AppInfo::formatAmount(
            (tx.kind == TransactionKind::Income) ? tx.amount : -tx.amount, currency);
        const QString signedText = (tx.kind == TransactionKind::Income) ? (QStringLiteral("+") + formatted) : formatted;
        auto *amtLbl = new QLabel(signedText, this);
        amtLbl->setProperty("mono", true);
        amtLbl->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        amtLbl->setMinimumWidth(115);
        const QString amtColor = tx.isTransfer
                                     ? QStringLiteral("#2563EB")
                                     : (tx.kind == TransactionKind::Income ? QStringLiteral("#15803D")
                                                                           : QStringLiteral("#DC2626"));
        amtLbl->setStyleSheet(QStringLiteral("background: transparent; font-weight: 700; color: %1;").arg(amtColor));

        lay->addWidget(dateLbl);
        lay->addWidget(descLbl, 1);
        lay->addWidget(catPill);
        lay->addWidget(accLbl);
        lay->addWidget(amtLbl);
    }

    int txId() const { return m_txId; }

    void setSelected(bool sel)
    {
        if (property("selected").toBool() == sel) {
            return;
        }
        setProperty("selected", sel);
        style()->unpolish(this);
        style()->polish(this);
        update();
    }

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton && m_onClick) {
            m_onClick(m_txId);
        }
        QFrame::mousePressEvent(event);
    }

    void mouseDoubleClickEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton && m_onDoubleClick) {
            m_onDoubleClick(m_txId);
        }
        QFrame::mouseDoubleClickEvent(event);
    }

private:
    int m_txId = 0;
    std::function<void(int)> m_onClick;
    std::function<void(int)> m_onDoubleClick;
};

} // namespace

TransactionView::TransactionView(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(14);

    // En-tête éditorial de page
    auto *headerRow = new QHBoxLayout();
    auto *titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    auto *title = new QLabel(QStringLiteral("Transactions"), this);
    title->setProperty("pageTitle", true);
    auto *subtitle = new QLabel(
        QStringLiteral("Recherchez, filtrez, organisez par groupes animés et gérez vos opérations."), this);
    subtitle->setProperty("pageSubtitle", true);
    titleCol->addWidget(title);
    titleCol->addWidget(subtitle);

    m_editBtn = new QPushButton(QStringLiteral("Modifier"), this);
    m_editBtn->setCursor(Qt::PointingHandCursor);
    m_editBtn->setToolTip(QStringLiteral("Sélectionnez d'abord une transaction pour la modifier."));

    m_deleteBtn = new QPushButton(QStringLiteral("Supprimer"), this);
    m_deleteBtn->setProperty("danger", true);
    m_deleteBtn->setCursor(Qt::PointingHandCursor);
    m_deleteBtn->setToolTip(QStringLiteral("Sélectionnez d'abord une transaction pour la supprimer."));

    auto *transferBtn = new QPushButton(QStringLiteral("  Transférer"), this);
    transferBtn->setIcon(UiIcons::icon(UiIcons::Kind::Transfer, QColor(QStringLiteral("#2563EB")), 15));
    transferBtn->setCursor(Qt::PointingHandCursor);
    transferBtn->setToolTip(QStringLiteral("Transférer de l'argent entre deux comptes (manuel ou automatique)"));

    auto *addBtn = new QPushButton(QStringLiteral("  Nouvelle transaction"), this);
    addBtn->setProperty("primary", true);
    addBtn->setIcon(UiIcons::icon(UiIcons::Kind::Plus, QColor(Qt::white), 16));
    addBtn->setCursor(Qt::PointingHandCursor);
    addBtn->setToolTip(QStringLiteral("Ajouter un nouveau revenu ou une dépense"));

    headerRow->addLayout(titleCol, 1);
    headerRow->addWidget(m_editBtn);
    headerRow->addWidget(m_deleteBtn);
    headerRow->addWidget(transferBtn);
    headerRow->addWidget(addBtn);

    // Carte dédiée aux filtres multicritères
    auto *filterCard = new QFrame(this);
    filterCard->setProperty("card", true);
    auto *filterLayout = new QVBoxLayout(filterCard);
    filterLayout->setContentsMargins(14, 12, 14, 12);
    m_filterBar = new FilterBar(m_context, filterCard);
    filterLayout->addWidget(m_filterBar);

    m_model = new TransactionTableModel(m_context, this);
    m_proxy = new TransactionFilterProxyModel(this);
    m_proxy->setSourceModel(m_model);

    // Carte encadrée contenant la barre d'organisation + le tableau / groupes animés
    auto *tableCard = new QFrame(this);
    tableCard->setProperty("card", true);
    auto *tableCardLay = new QVBoxLayout(tableCard);
    tableCardLay->setContentsMargins(14, 12, 14, 12);
    tableCardLay->setSpacing(10);

    auto *orgBar = new QHBoxLayout();
    orgBar->setSpacing(6);
    auto *orgLbl = new QLabel(QStringLiteral("Organiser par :"), tableCard);
    orgLbl->setProperty("muted", true);
    orgBar->addWidget(orgLbl);

    m_groupModeButtons = new QButtonGroup(this);
    m_groupModeButtons->setExclusive(true);
    const struct {
        const char *label;
        GroupMode mode;
    } orgModes[] = {
        {"Mois", GroupByMonth},
        {"Catégorie", GroupByCategory},
        {"Compte", GroupByAccount},
        {"Type", GroupByKind},
        {"Liste simple", FlatTable}
    };
    for (const auto &om : orgModes) {
        auto *btn = new QPushButton(QString::fromUtf8(om.label), tableCard);
        btn->setCheckable(true);
        btn->setProperty("segment", true);
        btn->setCursor(Qt::PointingHandCursor);
        if (om.mode == m_groupMode) {
            btn->setChecked(true);
        }
        m_groupModeButtons->addButton(btn, static_cast<int>(om.mode));
        orgBar->addWidget(btn);
    }
    orgBar->addStretch();

    m_countBadge = new QLabel(QStringLiteral("0 opération"), tableCard);
    m_countBadge->setProperty("badge", QStringLiteral("neutral"));
    orgBar->addWidget(m_countBadge);

    m_contentStack = new QStackedWidget(tableCard);

    m_table = new QTableView(m_contentStack);
    m_table->setStyleSheet(QStringLiteral("QTableView { border: none; background: transparent; }"));
    m_table->setModel(m_proxy);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->setSortingEnabled(true);
    m_table->setMouseTracking(true);
    m_table->viewport()->setMouseTracking(true);
    m_table->setCursor(Qt::PointingHandCursor);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(38);
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(TransactionTableModel::DescriptionColumn, QHeaderView::Stretch);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    m_groupsScroll = new QScrollArea(m_contentStack);
    m_groupsScroll->setWidgetResizable(true);
    m_groupsScroll->setFrameShape(QFrame::NoFrame);
    m_groupsContainer = new QWidget(m_groupsScroll);
    m_groupsContainer->setObjectName(QStringLiteral("scrollContent"));
    auto *groupsLay = new QVBoxLayout(m_groupsContainer);
    groupsLay->setContentsMargins(2, 2, 6, 4);
    groupsLay->setSpacing(10);
    groupsLay->addStretch();
    m_groupsScroll->setWidget(m_groupsContainer);

    m_contentStack->addWidget(m_table);
    m_contentStack->addWidget(m_groupsScroll);

    tableCardLay->addLayout(orgBar);
    tableCardLay->addWidget(m_contentStack, 1);

    layout->addLayout(headerRow);
    layout->addWidget(filterCard);
    layout->addWidget(tableCard, 1);

    connect(m_filterBar, &FilterBar::filterChanged, m_model, &TransactionTableModel::setFilter);
    connect(m_filterBar, &FilterBar::quickTextChanged, m_proxy, &TransactionFilterProxyModel::setQuickText);
    connect(addBtn, &QPushButton::clicked, this, &TransactionView::onAdd);
    connect(transferBtn, &QPushButton::clicked, this, &TransactionView::onTransfer);
    connect(m_editBtn, &QPushButton::clicked, this, &TransactionView::onEdit);
    connect(m_deleteBtn, &QPushButton::clicked, this, &TransactionView::onDelete);
    connect(m_table, &QTableView::doubleClicked, this, &TransactionView::onEdit);
    connect(m_groupModeButtons, qOverload<int>(&QButtonGroup::buttonClicked), this, [this](int id) {
        m_groupMode = static_cast<GroupMode>(id);
        rebuildGroupedView();
    });

    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &TransactionView::syncSelectionButtons);
    connect(m_proxy, &QAbstractItemModel::modelReset, this, &TransactionView::rebuildGroupedView);
    connect(m_proxy, &QAbstractItemModel::rowsInserted, this, &TransactionView::rebuildGroupedView);
    connect(m_proxy, &QAbstractItemModel::rowsRemoved, this, &TransactionView::rebuildGroupedView);

    rebuildGroupedView();
}

void TransactionView::rebuildGroupedView()
{
    const int rowCount = m_proxy->rowCount();
    m_countBadge->setText(rowCount > 1 ? QStringLiteral("%1 opérations").arg(rowCount)
                                       : QStringLiteral("%1 opération").arg(rowCount));

    if (m_groupMode == FlatTable) {
        m_contentStack->setCurrentIndex(0);
        syncSelectionButtons();
        return;
    }

    m_contentStack->setCurrentIndex(1);

    // Nettoyage propre des anciens groupes
    m_groupRowWidgets.clear();
    m_selectedGroupTxId = 0;
    auto *groupsLay = static_cast<QVBoxLayout *>(m_groupsContainer->layout());
    while (groupsLay->count() > 0) {
        QLayoutItem *item = groupsLay->takeAt(0);
        if (item->widget() != nullptr) {
            item->widget()->deleteLater();
        }
        delete item;
    }

    if (rowCount == 0) {
        auto *emptyLbl = new QLabel(QStringLiteral("Aucune transaction ne correspond à ces filtres."), m_groupsContainer);
        emptyLbl->setProperty("muted", true);
        emptyLbl->setAlignment(Qt::AlignCenter);
        groupsLay->addSpacing(24);
        groupsLay->addWidget(emptyLbl);
        groupsLay->addStretch();
        syncSelectionButtons();
        return;
    }

    QHash<int, Account> accMap;
    for (const Account &a : m_context.accounts().findAll()) {
        accMap.insert(a.id, a);
    }
    QHash<int, Category> catMap;
    for (const Category &c : m_context.categories().findAll()) {
        catMap.insert(c.id, c);
    }

    struct GroupBucket
    {
        QString key;
        QString title;
        QColor color;
        qint64 net = 0;
        QList<Transaction> rows;
    };

    QList<GroupBucket> buckets;
    QHash<QString, int> bucketIndex;
    const QLocale fr(QLocale::French);

    for (int r = 0; r < rowCount; ++r) {
        const QModelIndex srcIdx = m_proxy->mapToSource(m_proxy->index(r, 0));
        const Transaction tx = m_model->transactionAt(srcIdx.row());
        const Category cat = catMap.value(tx.categoryId);
        const Account acc = accMap.value(tx.accountId);

        QString gKey;
        QString gTitle;
        QColor gColor(QStringLiteral("#64748B"));

        if (m_groupMode == GroupByMonth) {
            gKey = tx.date.toString(QStringLiteral("yyyy-MM"));
            const QString monthName = fr.toString(tx.date, QStringLiteral("MMMM yyyy"));
            gTitle = monthName.isEmpty() ? gKey : (monthName.left(1).toUpper() + monthName.mid(1));
            gColor = QColor(QStringLiteral("#0F9D58"));
        } else if (m_groupMode == GroupByCategory) {
            if (tx.isTransfer) {
                gKey = QStringLiteral("transfer");
                gTitle = QStringLiteral("Virements entre comptes");
                gColor = QColor(QStringLiteral("#2563EB"));
            } else {
                gKey = QString::number(tx.categoryId);
                gTitle = cat.name.isEmpty() ? QStringLiteral("Non catégorisé") : cat.name;
                gColor = QColor(cat.color.isEmpty() ? QStringLiteral("#64748B") : cat.color);
            }
        } else if (m_groupMode == GroupByAccount) {
            gKey = QString::number(tx.accountId);
            gTitle = acc.name.isEmpty() ? QStringLiteral("Compte") : acc.name;
            gColor = QColor(acc.color.isEmpty() ? QStringLiteral("#11130C") : acc.color);
        } else {
            if (tx.isTransfer) {
                gKey = QStringLiteral("transfer");
                gTitle = QStringLiteral("Virements entre comptes");
                gColor = QColor(QStringLiteral("#2563EB"));
            } else if (tx.kind == TransactionKind::Income) {
                gKey = QStringLiteral("income");
                gTitle = QStringLiteral("Revenus");
                gColor = QColor(QStringLiteral("#15803D"));
            } else {
                gKey = QStringLiteral("expense");
                gTitle = QStringLiteral("Dépenses");
                gColor = QColor(QStringLiteral("#DC2626"));
            }
        }

        if (!bucketIndex.contains(gKey)) {
            bucketIndex.insert(gKey, buckets.size());
            buckets.append({gKey, gTitle, gColor, 0, {}});
        }
        GroupBucket &b = buckets[bucketIndex.value(gKey)];
        b.rows.append(tx);
        if (!tx.isTransfer) {
            b.net += (tx.kind == TransactionKind::Income) ? tx.amount : -tx.amount;
        } else {
            b.net += tx.amount;
        }
    }

    int cardIdx = 0;
    for (const GroupBucket &b : buckets) {
        const bool isTransferGroup = (b.key == QStringLiteral("transfer"));
        const QString sumTxt = isTransferGroup
                                   ? QStringLiteral("Flux : %1").arg(AppInfo::formatAmount(b.net))
                                   : ((b.net >= 0 ? QStringLiteral("+") : QString()) + AppInfo::formatAmount(b.net));
        const QColor sumCol = isTransferGroup
                                  ? QColor(QStringLiteral("#2563EB"))
                                  : (b.net >= 0 ? QColor(QStringLiteral("#15803D"))
                                                : QColor(QStringLiteral("#DC2626")));

        auto *card = new AnimatedGroupCard(
            b.title,
            QStringLiteral("%1 op.").arg(b.rows.size()),
            sumTxt,
            b.color,
            sumCol,
            qMin(cardIdx * 38, 220),
            m_groupsContainer);

        for (const Transaction &tx : b.rows) {
            const Category cat = catMap.value(tx.categoryId);
            const Account acc = accMap.value(tx.accountId);
            const QColor rowColor = tx.isTransfer
                                        ? QColor(QStringLiteral("#2563EB"))
                                        : QColor(cat.color.isEmpty() ? QStringLiteral("#64748B") : cat.color);
            auto *rowW = new GroupedTxRowWidget(
                tx.id,
                tx,
                cat.name.isEmpty() ? QStringLiteral("Non catégorisé") : cat.name,
                rowColor,
                acc.name,
                acc.currency.isEmpty() ? QStringLiteral("XOF") : acc.currency,
                [this](int clickedId) {
                    m_selectedGroupTxId = clickedId;
                    for (QWidget *w : m_groupRowWidgets) {
                        auto *rw = static_cast<GroupedTxRowWidget *>(w);
                        rw->setSelected(rw->txId() == clickedId);
                    }
                    syncSelectionButtons();
                },
                [this](int dblId) {
                    m_selectedGroupTxId = dblId;
                    onEdit();
                },
                card);
            m_groupRowWidgets.append(rowW);
            card->addRowWidget(rowW);
        }

        groupsLay->addWidget(card);
        ++cardIdx;
    }

    groupsLay->addStretch();
    syncSelectionButtons();
}

void TransactionView::syncSelectionButtons()
{
    const bool hasSel = (m_groupMode == FlatTable)
                            ? m_table->currentIndex().isValid()
                            : (m_selectedGroupTxId > 0);
    m_editBtn->setEnabled(hasSel);
    m_deleteBtn->setEnabled(hasSel);
}

void TransactionView::onAdd()
{
    if (m_context.accounts().findAll().isEmpty()) {
        QMessageBox::information(this,
                                 QStringLiteral("Aucun compte"),
                                 QStringLiteral("Créez d'abord au moins un compte dans l'onglet Comptes."));
        return;
    }

    TransactionDialog dlg(m_context, Transaction(), this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    Transaction tx = dlg.result();
    if (!m_context.transactions().add(tx)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.transactions().lastError());
    }
}

void TransactionView::onTransfer()
{
    if (m_context.accounts().findAll().size() < 2) {
        QMessageBox::information(
            this,
            QStringLiteral("Deux comptes requis"),
            QStringLiteral("Créez au moins deux comptes dans l'onglet Comptes pour effectuer un virement."));
        return;
    }
    TransferDialog dlg(m_context, this);
    dlg.exec();
}

void TransactionView::onEdit()
{
    Transaction current;
    if (m_groupMode == FlatTable) {
        const int row = selectedSourceRow();
        if (row < 0) {
            return;
        }
        current = m_model->transactionAt(row);
    } else {
        if (m_selectedGroupTxId <= 0 || !m_context.transactions().findById(m_selectedGroupTxId, current)) {
            return;
        }
    }

    TransactionDialog dlg(m_context, current, this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    if (!m_context.transactions().update(dlg.result())) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.transactions().lastError());
    }
}

void TransactionView::onDelete()
{
    Transaction current;
    if (m_groupMode == FlatTable) {
        const int row = selectedSourceRow();
        if (row < 0) {
            return;
        }
        current = m_model->transactionAt(row);
    } else {
        if (m_selectedGroupTxId <= 0 || !m_context.transactions().findById(m_selectedGroupTxId, current)) {
            return;
        }
    }

    const auto answer = QMessageBox::question(
        this,
        QStringLiteral("Supprimer la transaction"),
        QStringLiteral("Supprimer définitivement '%1' ?").arg(current.description));
    if (answer != QMessageBox::Yes) {
        return;
    }

    if (!m_context.transactions().remove(current.id)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.transactions().lastError());
    }
}

int TransactionView::selectedSourceRow() const
{
    const QModelIndex proxyIndex = m_table->currentIndex();
    if (!proxyIndex.isValid()) {
        return -1;
    }
    return m_proxy->mapToSource(proxyIndex).row();
}
