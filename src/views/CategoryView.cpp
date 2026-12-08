/**
 * @file CategoryView.cpp
 * @brief Implémentation soignée de la vue des catégories (F3, B4).
 * @author Groupe 08
 */

#include "views/CategoryView.h"

#include "qtmodels/CategoryTableModel.h"
#include "services/AppContext.h"
#include "services/CategoryService.h"
#include "services/SettingsService.h"
#include "views/CategoryDialog.h"
#include "views/UiIcons.h"

#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>
#include <QVariant>

CategoryView::CategoryView(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(14);

    auto *headerRow = new QHBoxLayout();
    auto *titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    auto *title = new QLabel(QStringLiteral("Catégories"), this);
    title->setProperty("pageTitle", true);
    auto *subtitle = new QLabel(QStringLiteral("Organisez vos flux avec des catégories colorées (revenus, dépenses ou mixtes)."), this);
    subtitle->setProperty("pageSubtitle", true);
    titleCol->addWidget(title);
    titleCol->addWidget(subtitle);

    auto *editBtn = new QPushButton(QStringLiteral("Modifier"), this);
    editBtn->setCursor(Qt::PointingHandCursor);
    editBtn->setToolTip(QStringLiteral("Modifier la categorie selectionnee"));
    auto *deleteBtn = new QPushButton(QStringLiteral("Supprimer"), this);
    deleteBtn->setProperty("danger", true);
    deleteBtn->setCursor(Qt::PointingHandCursor);
    deleteBtn->setToolTip(QStringLiteral("Supprimer la categorie selectionnee"));
    auto *addBtn = new QPushButton(QStringLiteral("  Nouvelle catégorie"), this);
    addBtn->setProperty("primary", true);
    addBtn->setIcon(UiIcons::icon(UiIcons::Kind::Plus, QColor(Qt::white), 16));
    addBtn->setCursor(Qt::PointingHandCursor);
    addBtn->setToolTip(QStringLiteral("Creer une nouvelle categorie"));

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
    m_table->verticalHeader()->setDefaultSectionSize(38);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    layout->addLayout(headerRow);
    layout->addWidget(m_table, 1);

    // Regles d'auto-categorisation (mot-cle dans description -> categorie cible)
    auto *rulesCard = new QFrame(this);
    rulesCard->setProperty("card", true);
    auto *rulesLay = new QVBoxLayout(rulesCard);
    rulesLay->setContentsMargins(14, 12, 14, 12);
    rulesLay->setSpacing(8);
    auto *rulesTitle = new QLabel(QStringLiteral("Règles d'auto-catégorisation (saisie & Ctrl+K)"), rulesCard);
    rulesTitle->setProperty("sectionTitle", true);

    auto *addRuleRow = new QHBoxLayout();
    m_ruleKeywordEdit = new QLineEdit(rulesCard);
    m_ruleKeywordEdit->setPlaceholderText(QStringLiteral("Si libellé contient (ex. SENELEC, ORANGE, TAXI)..."));
    m_ruleCategoryCombo = new QComboBox(rulesCard);
    auto *addRuleBtn = new QPushButton(QStringLiteral("+ Règle"), rulesCard);
    addRuleBtn->setCursor(Qt::PointingHandCursor);
    auto *delRuleBtn = new QPushButton(QStringLiteral("Suppr."), rulesCard);
    delRuleBtn->setProperty("danger", true);
    delRuleBtn->setCursor(Qt::PointingHandCursor);

    addRuleRow->addWidget(m_ruleKeywordEdit, 1);
    addRuleRow->addWidget(m_ruleCategoryCombo);
    addRuleRow->addWidget(addRuleBtn);
    addRuleRow->addWidget(delRuleBtn);

    m_rulesList = new QListWidget(rulesCard);
    m_rulesList->setMaximumHeight(96);

    rulesLay->addWidget(rulesTitle);
    rulesLay->addLayout(addRuleRow);
    rulesLay->addWidget(m_rulesList);
    layout->addWidget(rulesCard);

    connect(addRuleBtn, &QPushButton::clicked, this, [this]() {
        const QString kw = m_ruleKeywordEdit->text().trimmed();
        const int catId = m_ruleCategoryCombo->currentData().toInt();
        if (kw.isEmpty() || catId <= 0) {
            return;
        }
        QList<AutoCategoryRule> rules = m_context.settings().autoCategoryRules();
        rules.append({kw, catId});
        m_context.settings().saveAutoCategoryRules(rules);
        m_ruleKeywordEdit->clear();
        reloadRules();
    });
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
    connect(&m_context.categories(), &CategoryService::categoriesChanged, this, &CategoryView::reloadRules);
    reloadRules();

    connect(addBtn, &QPushButton::clicked, this, &CategoryView::onAdd);
    connect(editBtn, &QPushButton::clicked, this, &CategoryView::onEdit);
    connect(deleteBtn, &QPushButton::clicked, this, &CategoryView::onDelete);
    connect(m_table, &QTableView::doubleClicked, this, &CategoryView::onEdit);

    auto syncSelection = [this, editBtn, deleteBtn]() {
        const bool hasSel = m_table->currentIndex().isValid();
        editBtn->setEnabled(hasSel);
        deleteBtn->setEnabled(hasSel);
    };
    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged, this, syncSelection);
    connect(m_model, &QAbstractItemModel::modelReset, this, syncSelection);
    syncSelection();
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
    if (m_ruleCategoryCombo == nullptr || m_rulesList == nullptr) {
        return;
    }
    const QList<Category> cats = m_context.categories().findAll();
    m_ruleCategoryCombo->clear();
    for (const Category &c : cats) {
        m_ruleCategoryCombo->addItem(c.name, c.id);
    }

    m_rulesList->clear();
    for (const AutoCategoryRule &r : m_context.settings().autoCategoryRules()) {
        QString catName = QStringLiteral("#%1").arg(r.categoryId);
        for (const Category &c : cats) {
            if (c.id == r.categoryId) {
                catName = c.name;
                break;
            }
        }
        m_rulesList->addItem(QStringLiteral("\"%1\"  ->  %2").arg(r.keyword, catName));
    }
}
