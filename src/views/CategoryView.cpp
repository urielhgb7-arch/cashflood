/**
 * @file CategoryView.cpp
 * @brief Implémentation des catégories et des règles "Si" par glisser-déposer (F3, B4).
 * @author Groupe 08
 */

#include "views/CategoryView.h"

#include "qtmodels/CategoryTableModel.h"
#include "services/AppContext.h"
#include "services/CategoryService.h"
#include "services/SettingsService.h"
#include "services/TransactionService.h"
#include "views/CategoryDialog.h"
#include "views/UiIcons.h"

#include <QAbstractItemView>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QMimeData>
#include <QPixmap>
#include <QPushButton>
#include <QSet>
#include <QTableView>
#include <QVBoxLayout>
#include <QVariant>
#include <functional>

namespace {

const QString kRuleKeywordMime = QStringLiteral("application/x-cashflood-rule-keyword");

/**
 * @brief Liste source des mots-clés glissables pour créer une règle "Si libellé contient".
 */
class KeywordDragList : public QListWidget
{
public:
    explicit KeywordDragList(QWidget *parent = nullptr)
        : QListWidget(parent)
    {
        setDragEnabled(true);
        setDragDropMode(QAbstractItemView::DragOnly);
        setCursor(Qt::OpenHandCursor);
    }

protected:
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QMimeData *mimeData(const QList<QListWidgetItem *> &items) const override
#else
    QMimeData *mimeData(const QList<QListWidgetItem *> items) const override
#endif
    {
        auto *mime = new QMimeData();
        if (!items.isEmpty()) {
            const QString kw = items.first()->data(Qt::UserRole).toString();
            mime->setData(kRuleKeywordMime, kw.toUtf8());
            mime->setText(kw);
        }
        return mime;
    }

    QStringList mimeTypes() const override
    {
        return QStringList{kRuleKeywordMime, QStringLiteral("text/plain")};
    }
};

/**
 * @brief Liste cible des catégories acceptant le dépôt d'un mot-clé pour créer la règle.
 */
class CategoryDropList : public QListWidget
{
public:
    using DropFn = std::function<void(const QString &, int, const QString &)>;

    explicit CategoryDropList(DropFn onDrop, QWidget *parent = nullptr)
        : QListWidget(parent)
        , m_onDrop(std::move(onDrop))
    {
        setAcceptDrops(true);
        setDropIndicatorShown(true);
        setDragDropMode(QAbstractItemView::DropOnly);
    }

protected:
    void dragEnterEvent(QDragEnterEvent *event) override
    {
        if (event->mimeData()->hasFormat(kRuleKeywordMime) || event->mimeData()->hasText()) {
            event->acceptProposedAction();
            return;
        }
        QListWidget::dragEnterEvent(event);
    }

    void dragMoveEvent(QDragMoveEvent *event) override
    {
        if (event->mimeData()->hasFormat(kRuleKeywordMime) || event->mimeData()->hasText()) {
            if (QListWidgetItem *hover = itemAt(event->pos())) {
                setCurrentItem(hover);
            }
            event->acceptProposedAction();
            return;
        }
        QListWidget::dragMoveEvent(event);
    }

    void dropEvent(QDropEvent *event) override
    {
        QListWidgetItem *target = itemAt(event->pos());
        if (target == nullptr) {
            target = currentItem();
        }
        if (target == nullptr) {
            event->ignore();
            return;
        }

        QString kw;
        if (event->mimeData()->hasFormat(kRuleKeywordMime)) {
            kw = QString::fromUtf8(event->mimeData()->data(kRuleKeywordMime));
        } else if (event->mimeData()->hasText()) {
            kw = event->mimeData()->text();
        }
        kw = kw.trimmed();
        if (!kw.isEmpty() && m_onDrop) {
            m_onDrop(kw, target->data(Qt::UserRole).toInt(), target->data(Qt::UserRole + 1).toString());
            event->acceptProposedAction();
            return;
        }
        QListWidget::dropEvent(event);
    }

private:
    DropFn m_onDrop;
};

} // namespace

CategoryView::CategoryView(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 18, 24, 18);
    layout->setSpacing(12);

    auto *headerRow = new QHBoxLayout();
    auto *titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    auto *title = new QLabel(QStringLiteral("Catégories & Règles Glisser-Déposer"), this);
    title->setProperty("pageTitle", true);
    auto *subtitle = new QLabel(
        QStringLiteral("Glissez un mot-clé (à gauche) sur une catégorie (à droite) pour automatiser le classement."),
        this);
    subtitle->setProperty("pageSubtitle", true);
    titleCol->addWidget(title);
    titleCol->addWidget(subtitle);

    auto *editBtn = new QPushButton(QStringLiteral("Modifier"), this);
    editBtn->setCursor(Qt::PointingHandCursor);
    auto *deleteBtn = new QPushButton(QStringLiteral("Supprimer"), this);
    deleteBtn->setProperty("danger", true);
    deleteBtn->setCursor(Qt::PointingHandCursor);
    auto *addBtn = new QPushButton(QStringLiteral("  Nouvelle catégorie"), this);
    addBtn->setProperty("primary", true);
    addBtn->setIcon(UiIcons::icon(UiIcons::Kind::Plus, QColor(QStringLiteral("#0E1102")), 16));
    addBtn->setCursor(Qt::PointingHandCursor);

    headerRow->addLayout(titleCol, 1);
    headerRow->addWidget(editBtn);
    headerRow->addWidget(deleteBtn);
    headerRow->addWidget(addBtn);

    m_model = new CategoryTableModel(m_context, this);
    m_table = new QTableView(this);
    m_table->setModel(m_model);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->setMouseTracking(true);
    m_table->viewport()->setMouseTracking(true);
    m_table->setCursor(Qt::PointingHandCursor);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(36);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    // Constructeur de regles "Si" par Glisser-Deposer
    auto *rulesCard = new QFrame(this);
    rulesCard->setProperty("card", true);
    auto *rulesLay = new QVBoxLayout(rulesCard);
    rulesLay->setContentsMargins(14, 12, 14, 12);
    rulesLay->setSpacing(8);

    auto *rulesHead = new QHBoxLayout();
    auto *rulesTitle = new QLabel(QStringLiteral("Règles automatiques (Glisser un mot-clé -> Déposer sur une catégorie)"), rulesCard);
    rulesTitle->setProperty("sectionTitle", true);
    m_ruleStatusLabel = new QLabel(QStringLiteral("Astuce : maintenez et glissez un libellé sur une catégorie cible."), rulesCard);
    m_ruleStatusLabel->setProperty("muted", true);
    rulesHead->addWidget(rulesTitle, 1);
    rulesHead->addWidget(m_ruleStatusLabel);

    auto *addKwRow = new QHBoxLayout();
    m_ruleKeywordEdit = new QLineEdit(rulesCard);
    m_ruleKeywordEdit->setPlaceholderText(QStringLiteral("Ajouter un mot-clé personnalisé (ex. SENELEC, UBER, PHARMACIE)..."));
    auto *addKwBtn = new QPushButton(QStringLiteral("+ Ajouter à la banque"), rulesCard);
    addKwBtn->setCursor(Qt::PointingHandCursor);
    addKwRow->addWidget(m_ruleKeywordEdit, 1);
    addKwRow->addWidget(addKwBtn);

    auto *dragZones = new QHBoxLayout();
    dragZones->setSpacing(12);

    auto *col1 = new QVBoxLayout();
    auto *l1 = new QLabel(QStringLiteral("1. MOTS-CLÉS À GLISSER"), rulesCard);
    l1->setProperty("kpiTitle", true);
    m_keywordDragList = new KeywordDragList(rulesCard);
    m_keywordDragList->setMaximumHeight(135);
    col1->addWidget(l1);
    col1->addWidget(m_keywordDragList);

    auto *col2 = new QVBoxLayout();
    auto *l2 = new QLabel(QStringLiteral("2. DÉPOSER SUR CATÉGORIE"), rulesCard);
    l2->setProperty("kpiTitle", true);
    m_categoryDropList = new CategoryDropList(
        [this](const QString &kw, int catId, const QString &catName) {
            onKeywordDroppedOnCategory(kw, catId, catName);
        },
        rulesCard);
    m_categoryDropList->setMaximumHeight(135);
    col2->addWidget(l2);
    col2->addWidget(m_categoryDropList);

    auto *col3 = new QVBoxLayout();
    auto *l3Header = new QHBoxLayout();
    auto *l3 = new QLabel(QStringLiteral("3. RÈGLES ACTIVES"), rulesCard);
    l3->setProperty("kpiTitle", true);
    auto *delRuleBtn = new QPushButton(QStringLiteral("Suppr."), rulesCard);
    delRuleBtn->setProperty("danger", true);
    delRuleBtn->setCursor(Qt::PointingHandCursor);
    l3Header->addWidget(l3, 1);
    l3Header->addWidget(delRuleBtn);
    m_rulesList = new QListWidget(rulesCard);
    m_rulesList->setMaximumHeight(135);
    col3->addLayout(l3Header);
    col3->addWidget(m_rulesList);

    dragZones->addLayout(col1, 1);
    dragZones->addLayout(col2, 1);
    dragZones->addLayout(col3, 1);

    rulesLay->addLayout(rulesHead);
    rulesLay->addLayout(addKwRow);
    rulesLay->addLayout(dragZones);

    layout->addLayout(headerRow);
    layout->addWidget(m_table, 1);
    layout->addWidget(rulesCard);

    connect(addBtn, &QPushButton::clicked, this, &CategoryView::onAdd);
    connect(editBtn, &QPushButton::clicked, this, &CategoryView::onEdit);
    connect(deleteBtn, &QPushButton::clicked, this, &CategoryView::onDelete);
    connect(m_table, &QTableView::doubleClicked, this, &CategoryView::onEdit);

    connect(addKwBtn, &QPushButton::clicked, this, [this]() {
        const QString kw = m_ruleKeywordEdit->text().trimmed();
        if (kw.isEmpty()) {
            return;
        }
        auto *item = new QListWidgetItem(QStringLiteral("Si contient : %1").arg(kw));
        item->setData(Qt::UserRole, kw);
        m_keywordDragList->insertItem(0, item);
        m_keywordDragList->setCurrentItem(item);
        m_ruleKeywordEdit->clear();
    });
    connect(m_ruleKeywordEdit, &QLineEdit::returnPressed, addKwBtn, &QPushButton::click);

    connect(delRuleBtn, &QPushButton::clicked, this, [this]() {
        const int row = m_rulesList->currentRow();
        if (row < 0) {
            return;
        }
        QList<AutoCategoryRule> rules = m_context.settings().autoCategoryRules();
        if (row < rules.size()) {
            rules.removeAt(row);
            m_context.settings().saveAutoCategoryRules(rules);
            reloadRules();
        }
    });

    auto syncSelection = [this, editBtn, deleteBtn]() {
        const bool hasSel = m_table->currentIndex().isValid();
        editBtn->setEnabled(hasSel);
        deleteBtn->setEnabled(hasSel);
    };
    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged, this, syncSelection);
    connect(m_model, &QAbstractItemModel::modelReset, this, syncSelection);
    connect(&m_context.categories(), &CategoryService::categoriesChanged, this, &CategoryView::reloadRules);
    connect(&m_context.transactions(), &TransactionService::transactionsChanged, this, &CategoryView::populateKeywordBank);

    syncSelection();
    populateKeywordBank();
    reloadRules();
}

void CategoryView::populateKeywordBank()
{
    if (m_keywordDragList == nullptr) {
        return;
    }
    m_keywordDragList->clear();

    QSet<QString> seen;
    const QStringList suggestions = {
        QStringLiteral("SENELEC"),
        QStringLiteral("ORANGE MONEY"),
        QStringLiteral("WAVE"),
        QStringLiteral("LOYER"),
        QStringLiteral("SALAIRE"),
        QStringLiteral("TAXI"),
        QStringLiteral("SUPERMARCHÉ"),
        QStringLiteral("SNTS")
    };
    auto addKw = [this, &seen](const QString &kw) {
        const QString clean = kw.trimmed();
        if (clean.isEmpty() || seen.contains(clean.toLower())) {
            return;
        }
        seen.insert(clean.toLower());
        auto *item = new QListWidgetItem(QStringLiteral("Si contient : %1").arg(clean), m_keywordDragList);
        item->setData(Qt::UserRole, clean);
        item->setToolTip(QStringLiteral("Glissez '%1' sur une catégorie à droite").arg(clean));
    };

    for (const QString &s : suggestions) {
        addKw(s);
    }
    for (const Transaction &tx : m_context.transactions().search()) {
        if (!tx.description.trimmed().isEmpty()) {
            addKw(tx.description.split(QLatin1Char(' '), QString::SkipEmptyParts).first());
        }
    }
}

void CategoryView::onKeywordDroppedOnCategory(const QString &keyword, int categoryId, const QString &catName)
{
    if (keyword.trimmed().isEmpty() || categoryId <= 0) {
        return;
    }
    QList<AutoCategoryRule> rules = m_context.settings().autoCategoryRules();
    for (AutoCategoryRule &existing : rules) {
        if (existing.keyword.compare(keyword, Qt::CaseInsensitive) == 0) {
            existing.categoryId = categoryId;
            m_context.settings().saveAutoCategoryRules(rules);
            m_ruleStatusLabel->setText(QStringLiteral("Règle mise à jour : \"%1\" -> %2").arg(keyword, catName));
            reloadRules();
            return;
        }
    }
    rules.append({keyword, categoryId});
    m_context.settings().saveAutoCategoryRules(rules);
    m_ruleStatusLabel->setText(QStringLiteral("Nouvelle règle : Si contient \"%1\" -> %2").arg(keyword, catName));
    reloadRules();
}

void CategoryView::onAdd()
{
    CategoryDialog dlg(Category(), this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    Category cat = dlg.result();
    if (!m_context.categories().create(cat)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.categories().lastError());
    }
}

void CategoryView::onEdit()
{
    const QModelIndex idx = m_table->currentIndex();
    if (!idx.isValid()) {
        return;
    }

    CategoryDialog dlg(m_model->categoryAt(idx.row()), this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    if (!m_context.categories().update(dlg.result())) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.categories().lastError());
    }
}

void CategoryView::onDelete()
{
    const QModelIndex idx = m_table->currentIndex();
    if (!idx.isValid()) {
        return;
    }

    const Category cat = m_model->categoryAt(idx.row());
    const auto reply = QMessageBox::question(
        this,
        QStringLiteral("Supprimer la catégorie"),
        QStringLiteral("Supprimer '%1' ? Ses transactions seront déplacées vers 'Non catégorisé'.")
            .arg(cat.name));
    if (reply != QMessageBox::Yes) {
        return;
    }

    if (!m_context.categories().remove(cat.id)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.categories().lastError());
    }
}

void CategoryView::reloadRules()
{
    if (m_categoryDropList == nullptr || m_rulesList == nullptr) {
        return;
    }
    const QList<Category> cats = m_context.categories().findAll();
    const QList<AutoCategoryRule> rules = m_context.settings().autoCategoryRules();

    m_categoryDropList->clear();
    for (const Category &c : cats) {
        int count = 0;
        for (const AutoCategoryRule &r : rules) {
            if (r.categoryId == c.id) {
                ++count;
            }
        }
        QPixmap dot(12, 12);
        dot.fill(QColor(c.color.isEmpty() ? QStringLiteral("#D4F026") : c.color));
        auto *item = new QListWidgetItem(
            QIcon(dot),
            QStringLiteral("%1 (%2 règle(s))").arg(c.name).arg(count),
            m_categoryDropList);
        item->setData(Qt::UserRole, c.id);
        item->setData(Qt::UserRole + 1, c.name);
        item->setToolTip(QStringLiteral("Déposez un mot-clé ici pour lier à '%1'").arg(c.name));
    }

    m_rulesList->clear();
    for (const AutoCategoryRule &r : rules) {
        QString catName = QStringLiteral("#%1").arg(r.categoryId);
        for (const Category &c : cats) {
            if (c.id == r.categoryId) {
                catName = c.name;
                break;
            }
        }
        m_rulesList->addItem(QStringLiteral("Si contient \"%1\"  ->  %2").arg(r.keyword, catName));
    }
}
