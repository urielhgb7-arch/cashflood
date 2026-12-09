/**
 * @file AccountDialog.cpp
 * @brief Implémentation du dialogue de compte (F2).
 * @author Groupe 08
 */

#include "views/AccountDialog.h"

#include <QColorDialog>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

AccountDialog::AccountDialog(const Account &account, QWidget *parent)
    : QDialog(parent)
    , m_initial(account)
    , m_color(account.color.isEmpty() ? QStringLiteral("#2563EB") : account.color)
{
    setWindowTitle(account.id > 0 ? QStringLiteral("Modifier le compte")
                                  : QStringLiteral("Nouveau compte"));
    setMinimumWidth(360);

    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout();

    m_nameEdit = new QLineEdit(account.name, this);

    m_typeCombo = new QComboBox(this);
    m_typeCombo->addItem(QStringLiteral("Banque"), static_cast<int>(AccountType::Bank));
    m_typeCombo->addItem(QStringLiteral("Mobile Money"), static_cast<int>(AccountType::MobileMoney));
    m_typeCombo->addItem(QStringLiteral("Épargne"), static_cast<int>(AccountType::Savings));
    m_typeCombo->addItem(QStringLiteral("Portefeuille"), static_cast<int>(AccountType::Wallet));
    m_typeCombo->addItem(QStringLiteral("Autre"), static_cast<int>(AccountType::Other));
    const int idx = m_typeCombo->findData(static_cast<int>(account.type));
    if (idx >= 0) {
        m_typeCombo->setCurrentIndex(idx);
    }

    m_initialBalanceSpin = new QSpinBox(this);
    m_initialBalanceSpin->setRange(0, 1000000000);
    m_initialBalanceSpin->setSingleStep(1000);
    m_initialBalanceSpin->setValue(static_cast<int>(qMax<qint64>(0, account.initialBalance)));

    m_currencyEdit = new QLineEdit(account.currency.isEmpty() ? QStringLiteral("XOF") : account.currency, this);

    m_colorBtn = new QPushButton(this);
    updateColorButton();
    connect(m_colorBtn, &QPushButton::clicked, this, [this]() {
        const QColor chosen = QColorDialog::getColor(QColor(m_color), this, QStringLiteral("Couleur du compte"));
        if (chosen.isValid()) {
            m_color = chosen.name();
            updateColorButton();
        }
    });

    form->addRow(QStringLiteral("Nom :"), m_nameEdit);
    form->addRow(QStringLiteral("Type :"), m_typeCombo);
    form->addRow(QStringLiteral("Solde initial :"), m_initialBalanceSpin);
    form->addRow(QStringLiteral("Devise :"), m_currencyEdit);
    form->addRow(QStringLiteral("Couleur :"), m_colorBtn);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    layout->addLayout(form);
    layout->addWidget(buttons);
}

Account AccountDialog::result() const
{
    Account acc = m_initial;
    acc.name = m_nameEdit->text().trimmed();
    acc.type = static_cast<AccountType>(m_typeCombo->currentData().toInt());
    acc.initialBalance = m_initialBalanceSpin->value();
    acc.currency = m_currencyEdit->text().trimmed().isEmpty()
                       ? QStringLiteral("XOF")
                       : m_currencyEdit->text().trimmed().toUpper();
    acc.color = m_color;
    return acc;
}

void AccountDialog::updateColorButton()
{
    m_colorBtn->setText(m_color);
    m_colorBtn->setStyleSheet(QStringLiteral("background-color: %1; color: white;").arg(m_color));
}
