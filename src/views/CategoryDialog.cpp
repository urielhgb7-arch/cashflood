/**
 * @file CategoryDialog.cpp
 * @brief Implémentation du dialogue de catégorie (F3, B4).
 * @author Groupe 08
 */

#include "views/CategoryDialog.h"

#include <QColorDialog>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

CategoryDialog::CategoryDialog(const Category &category, QWidget *parent)
    : QDialog(parent)
    , m_initial(category)
    , m_color(category.color.isEmpty() ? QStringLiteral("#64748B") : category.color)
{
    setWindowTitle(category.id > 0 ? QStringLiteral("Modifier la catégorie")
                                   : QStringLiteral("Nouvelle catégorie"));
    setMinimumWidth(360);

    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout();

    m_nameEdit = new QLineEdit(category.name, this);

    m_kindCombo = new QComboBox(this);
    m_kindCombo->addItem(QStringLiteral("Dépense"), static_cast<int>(CategoryKind::Expense));
    m_kindCombo->addItem(QStringLiteral("Revenu"), static_cast<int>(CategoryKind::Income));
    m_kindCombo->addItem(QStringLiteral("Mixte (Revenu & Dépense)"), static_cast<int>(CategoryKind::Both));
    const int idx = m_kindCombo->findData(static_cast<int>(category.kind));
    if (idx >= 0) {
        m_kindCombo->setCurrentIndex(idx);
    }

    m_colorBtn = new QPushButton(this);
    updateColorButton();
    connect(m_colorBtn, &QPushButton::clicked, this, [this]() {
        const QColor chosen = QColorDialog::getColor(QColor(m_color), this, QStringLiteral("Couleur de la catégorie"));
        if (chosen.isValid()) {
            m_color = chosen.name();
            updateColorButton();
        }
    });

    m_iconEdit = new QLineEdit(category.icon.isEmpty() ? QStringLiteral("tag") : category.icon, this);

    form->addRow(QStringLiteral("Nom :"), m_nameEdit);
    form->addRow(QStringLiteral("Type :"), m_kindCombo);
    form->addRow(QStringLiteral("Couleur :"), m_colorBtn);
    form->addRow(QStringLiteral("Icône :"), m_iconEdit);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    layout->addLayout(form);
    layout->addWidget(buttons);
}

Category CategoryDialog::result() const
{
    Category cat = m_initial;
    cat.name = m_nameEdit->text().trimmed();
    cat.kind = static_cast<CategoryKind>(m_kindCombo->currentData().toInt());
    cat.color = m_color;
    cat.icon = m_iconEdit->text().trimmed();
    return cat;
}

void CategoryDialog::updateColorButton()
{
    m_colorBtn->setText(m_color);
    m_colorBtn->setStyleSheet(QStringLiteral("background-color: %1; color: white;").arg(m_color));
}
