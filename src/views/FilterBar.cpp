/**
 * @file FilterBar.cpp
 * @brief Implémentation de la barre de filtrage épurée à divulgation progressive (F5, B4).
 * @author Groupe 08
 */

#include "views/FilterBar.h"

#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/CategoryService.h"
#include "services/TagService.h"
#include "views/AmountStepperWidget.h"
#include "views/RichDateEdit.h"

#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QVariant>

FilterBar::FilterBar(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(8);

    // Ligne principale épurée : recherche texte + compte + type + bouton Filtres + reset
    auto *primaryRow = new QHBoxLayout();
    primaryRow->setSpacing(8);

    m_textEdit = new QLineEdit(this);
    m_textEdit->setPlaceholderText(QStringLiteral("Rechercher une transaction..."));

    m_accountCombo = new QComboBox(this);
    m_kindCombo = new QComboBox(this);
    m_kindCombo->addItem(QStringLiteral("Tous types"), -1);
    m_kindCombo->addItem(QStringLiteral("Revenus"), static_cast<int>(TransactionKind::Income));
    m_kindCombo->addItem(QStringLiteral("Dépenses"), static_cast<int>(TransactionKind::Expense));
    m_kindCombo->addItem(QStringLiteral("Virements"), 2);

    m_advancedToggleBtn = new QPushButton(QStringLiteral("Filtres ▾"), this);
    m_advancedToggleBtn->setCheckable(true);
    m_advancedToggleBtn->setProperty("segment", true);
    m_advancedToggleBtn->setCursor(Qt::PointingHandCursor);

    auto *resetBtn = new QPushButton(QStringLiteral("Effacer"), this);
    resetBtn->setCursor(Qt::PointingHandCursor);

    primaryRow->addWidget(m_textEdit, 1);
    primaryRow->addWidget(m_accountCombo);
    primaryRow->addWidget(m_kindCombo);
    primaryRow->addWidget(m_advancedToggleBtn);
    primaryRow->addWidget(resetBtn);

    // Panneau secondaire masqué par défaut (divulgation progressive)
    m_advancedPane = new QWidget(this);
    auto *advRow = new QHBoxLayout(m_advancedPane);
    advRow->setContentsMargins(0, 2, 0, 0);
    advRow->setSpacing(8);

    m_categoryCombo = new QComboBox(m_advancedPane);
    m_tagCombo = new QComboBox(m_advancedPane);

    m_dateCheck = new QCheckBox(QStringLiteral("Période :"), m_advancedPane);
    m_fromEdit = new RichDateEdit(QDate::currentDate().addMonths(-1), m_advancedPane);
    m_fromEdit->setEnabled(false);

    m_toEdit = new RichDateEdit(QDate::currentDate(), m_advancedPane);
    m_toEdit->setEnabled(false);

    m_minAmountStepper = new AmountStepperWidget(QStringLiteral("Min"), 10000, true, m_advancedPane);
    m_maxAmountStepper = new AmountStepperWidget(QStringLiteral("Max"), 25000, true, m_advancedPane);

    auto *quick20_100Btn = new QPushButton(QStringLiteral("20k - 100k"), m_advancedPane);
    quick20_100Btn->setProperty("segment", true);
    quick20_100Btn->setCursor(Qt::PointingHandCursor);
    quick20_100Btn->setToolTip(QStringLiteral("Filtrer les opérations entre 20 000 et 100 000"));

    auto *quick50kBtn = new QPushButton(QStringLiteral("> 50k"), m_advancedPane);
    quick50kBtn->setProperty("segment", true);
    quick50kBtn->setCursor(Qt::PointingHandCursor);
    quick50kBtn->setToolTip(QStringLiteral("Filtrer les opérations d'au moins 50 000"));

    advRow->addWidget(m_categoryCombo);
    advRow->addWidget(m_tagCombo);
    advRow->addWidget(m_dateCheck);
    advRow->addWidget(m_fromEdit);
    advRow->addWidget(m_toEdit);
    advRow->addWidget(m_minAmountStepper);
    advRow->addWidget(m_maxAmountStepper);
    advRow->addWidget(quick20_100Btn);
    advRow->addWidget(quick50kBtn);
    m_advancedPane->setVisible(false);

    root->addLayout(primaryRow);
    root->addWidget(m_advancedPane);

    connect(m_advancedToggleBtn, &QPushButton::toggled, this, [this](bool open) {
        m_advancedPane->setVisible(open);
        m_advancedToggleBtn->setText(open ? QStringLiteral("Filtres ▴") : QStringLiteral("Filtres ▾"));
    });

    connect(m_textEdit, &QLineEdit::textChanged, this, [this](const QString &t) {
        emit quickTextChanged(t);
        emitFilter();
    });
    connect(m_accountCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, &FilterBar::emitFilter);
    connect(m_categoryCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, &FilterBar::emitFilter);
    connect(m_kindCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, &FilterBar::emitFilter);
    connect(m_tagCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, &FilterBar::emitFilter);
    connect(m_dateCheck, &QCheckBox::toggled, this, [this](bool checked) {
        m_fromEdit->setEnabled(checked);
        m_toEdit->setEnabled(checked);
        emitFilter();
    });
    connect(m_fromEdit, &RichDateEdit::dateChanged, this, &FilterBar::emitFilter);
    connect(m_toEdit, &RichDateEdit::dateChanged, this, &FilterBar::emitFilter);
    connect(m_fromEdit, &RichDateEdit::weekRangeSelected, this, [this](const QDate &mon, const QDate &sun) {
        m_dateCheck->setChecked(true);
        m_fromEdit->setDate(mon);
        m_toEdit->setDate(sun);
        emitFilter();
    });
    connect(m_minAmountStepper, &AmountStepperWidget::valueChanged, this, &FilterBar::emitFilter);
    connect(m_maxAmountStepper, &AmountStepperWidget::valueChanged, this, &FilterBar::emitFilter);
    connect(quick20_100Btn, &QPushButton::clicked, this, [this]() {
        m_minAmountStepper->setValue(20000);
        m_maxAmountStepper->setValue(100000);
        emitFilter();
    });
    connect(quick50kBtn, &QPushButton::clicked, this, [this]() {
        m_minAmountStepper->setValue(50000);
        m_maxAmountStepper->setValue(-1);
        emitFilter();
    });
    connect(resetBtn, &QPushButton::clicked, this, &FilterBar::resetFilters);

    connect(&m_context.accounts(), &AccountService::accountsChanged, this, &FilterBar::reloadOptions);
    connect(&m_context.categories(), &CategoryService::categoriesChanged, this, &FilterBar::reloadOptions);
    connect(&m_context.tags(), &TagService::tagsChanged, this, &FilterBar::reloadOptions);
    connect(&m_context, &AppContext::dataReset, this, &FilterBar::reloadOptions);

    reloadOptions();
}

TransactionFilter FilterBar::currentFilter() const
{
    TransactionFilter f;
    f.text = m_textEdit->text().trimmed();
    f.accountId = m_accountCombo->currentData().toInt();
    f.categoryId = m_categoryCombo->currentData().toInt();
    const int kindSel = m_kindCombo->currentData().toInt();
    if (kindSel == 2) {
        f.kind = -1;
        f.transferFilter = 1;
    } else {
        f.kind = kindSel;
        f.transferFilter = -1;
    }
    f.tagId = m_tagCombo->currentData().toInt();
    if (m_dateCheck->isChecked()) {
        f.from = m_fromEdit->date();
        f.to = m_toEdit->date();
    }
    f.minAmount = m_minAmountStepper->value();
    f.maxAmount = m_maxAmountStepper->value();
    return f;
}

void FilterBar::reloadOptions()
{
    const int prevAcc = m_accountCombo->currentData().toInt();
    const int prevCat = m_categoryCombo->currentData().toInt();
    const int prevTag = m_tagCombo->currentData().toInt();

    m_accountCombo->blockSignals(true);
    m_accountCombo->clear();
    m_accountCombo->addItem(QStringLiteral("Tous comptes"), 0);
    for (const Account &acc : m_context.accounts().findAll()) {
        m_accountCombo->addItem(acc.name, acc.id);
    }
    const int accIdx = m_accountCombo->findData(prevAcc);
    m_accountCombo->setCurrentIndex(accIdx >= 0 ? accIdx : 0);
    m_accountCombo->blockSignals(false);

    m_categoryCombo->blockSignals(true);
    m_categoryCombo->clear();
    m_categoryCombo->addItem(QStringLiteral("Toutes catégories"), 0);
    for (const Category &cat : m_context.categories().findAll()) {
        m_categoryCombo->addItem(cat.name, cat.id);
    }
    const int catIdx = m_categoryCombo->findData(prevCat);
    m_categoryCombo->setCurrentIndex(catIdx >= 0 ? catIdx : 0);
    m_categoryCombo->blockSignals(false);

    m_tagCombo->blockSignals(true);
    m_tagCombo->clear();
    m_tagCombo->addItem(QStringLiteral("Toutes étiquettes"), 0);
    for (const Tag &tag : m_context.tags().findAll()) {
        m_tagCombo->addItem(tag.name, tag.id);
    }
    const int tagIdx = m_tagCombo->findData(prevTag);
    m_tagCombo->setCurrentIndex(tagIdx >= 0 ? tagIdx : 0);
    m_tagCombo->blockSignals(false);
}

void FilterBar::resetFilters()
{
    m_textEdit->clear();
    m_accountCombo->setCurrentIndex(0);
    m_categoryCombo->setCurrentIndex(0);
    m_kindCombo->setCurrentIndex(0);
    m_tagCombo->setCurrentIndex(0);
    m_dateCheck->setChecked(false);
    m_minAmountStepper->setValue(-1);
    m_maxAmountStepper->setValue(-1);
    emitFilter();
}

void FilterBar::emitFilter()
{
    emit filterChanged(currentFilter());
}
