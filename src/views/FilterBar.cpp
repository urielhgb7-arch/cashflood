/**
 * @file FilterBar.cpp
 * @brief Implémentation de la barre de filtrage multicritère (F5, B4).
 * @author Groupe 08
 */

#include "views/FilterBar.h"

#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/CategoryService.h"
#include "services/TagService.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>

FilterBar::FilterBar(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *grid = new QGridLayout(this);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(8);
    grid->setVerticalSpacing(6);

    m_textEdit = new QLineEdit(this);
    m_textEdit->setPlaceholderText(QStringLiteral("Rechercher dans les transactions..."));

    m_accountCombo = new QComboBox(this);
    m_categoryCombo = new QComboBox(this);
    m_tagCombo = new QComboBox(this);

    m_kindCombo = new QComboBox(this);
    m_kindCombo->addItem(QStringLiteral("Tous les types"), -1);
    m_kindCombo->addItem(QStringLiteral("Revenus"), static_cast<int>(TransactionKind::Income));
    m_kindCombo->addItem(QStringLiteral("Dépenses"), static_cast<int>(TransactionKind::Expense));

    m_dateCheck = new QCheckBox(QStringLiteral("Période :"), this);
    m_fromEdit = new QDateEdit(QDate::currentDate().addMonths(-1), this);
    m_fromEdit->setCalendarPopup(true);
    m_fromEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    m_fromEdit->setEnabled(false);

    m_toEdit = new QDateEdit(QDate::currentDate(), this);
    m_toEdit->setCalendarPopup(true);
    m_toEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    m_toEdit->setEnabled(false);

    m_minAmountSpin = new QSpinBox(this);
    m_minAmountSpin->setRange(-1, 1000000000);
    m_minAmountSpin->setSpecialValueText(QStringLiteral("Min"));
    m_minAmountSpin->setValue(-1);

    m_maxAmountSpin = new QSpinBox(this);
    m_maxAmountSpin->setRange(-1, 1000000000);
    m_maxAmountSpin->setSpecialValueText(QStringLiteral("Max"));
    m_maxAmountSpin->setValue(-1);

    auto *resetBtn = new QPushButton(QStringLiteral("Réinitialiser"), this);

    grid->addWidget(m_textEdit, 0, 0, 1, 2);
    grid->addWidget(m_accountCombo, 0, 2);
    grid->addWidget(m_categoryCombo, 0, 3);
    grid->addWidget(m_kindCombo, 0, 4);
    grid->addWidget(m_tagCombo, 0, 5);

    grid->addWidget(m_dateCheck, 1, 0);
    grid->addWidget(m_fromEdit, 1, 1);
    grid->addWidget(m_toEdit, 1, 2);
    grid->addWidget(m_minAmountSpin, 1, 3);
    grid->addWidget(m_maxAmountSpin, 1, 4);
    grid->addWidget(resetBtn, 1, 5);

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
    connect(m_fromEdit, &QDateEdit::dateChanged, this, &FilterBar::emitFilter);
    connect(m_toEdit, &QDateEdit::dateChanged, this, &FilterBar::emitFilter);
    connect(m_minAmountSpin, qOverload<int>(&QSpinBox::valueChanged), this, &FilterBar::emitFilter);
    connect(m_maxAmountSpin, qOverload<int>(&QSpinBox::valueChanged), this, &FilterBar::emitFilter);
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
    f.kind = m_kindCombo->currentData().toInt();
    f.tagId = m_tagCombo->currentData().toInt();
    if (m_dateCheck->isChecked()) {
        f.from = m_fromEdit->date();
        f.to = m_toEdit->date();
    }
    f.minAmount = m_minAmountSpin->value();
    f.maxAmount = m_maxAmountSpin->value();
    return f;
}

void FilterBar::reloadOptions()
{
    const int prevAcc = m_accountCombo->currentData().toInt();
    const int prevCat = m_categoryCombo->currentData().toInt();
    const int prevTag = m_tagCombo->currentData().toInt();

    m_accountCombo->blockSignals(true);
    m_accountCombo->clear();
    m_accountCombo->addItem(QStringLiteral("Tous les comptes"), 0);
    for (const Account &acc : m_context.accounts().findAll()) {
        m_accountCombo->addItem(acc.name, acc.id);
    }
    const int accIdx = m_accountCombo->findData(prevAcc);
    m_accountCombo->setCurrentIndex(accIdx >= 0 ? accIdx : 0);
    m_accountCombo->blockSignals(false);

    m_categoryCombo->blockSignals(true);
    m_categoryCombo->clear();
    m_categoryCombo->addItem(QStringLiteral("Toutes les catégories"), 0);
    for (const Category &cat : m_context.categories().findAll()) {
        m_categoryCombo->addItem(cat.name, cat.id);
    }
    const int catIdx = m_categoryCombo->findData(prevCat);
    m_categoryCombo->setCurrentIndex(catIdx >= 0 ? catIdx : 0);
    m_categoryCombo->blockSignals(false);

    m_tagCombo->blockSignals(true);
    m_tagCombo->clear();
    m_tagCombo->addItem(QStringLiteral("Toutes les étiquettes"), 0);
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
    m_minAmountSpin->setValue(-1);
    m_maxAmountSpin->setValue(-1);
    emitFilter();
}

void FilterBar::emitFilter()
{
    emit filterChanged(currentFilter());
}
