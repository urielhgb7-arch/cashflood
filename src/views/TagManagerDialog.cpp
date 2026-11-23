/**
 * @file TagManagerDialog.cpp
 * @brief Implémentation du gestionnaire d'étiquettes colorées (B4).
 * @author Groupe 08
 */

#include "views/TagManagerDialog.h"

#include "qtmodels/TagListModel.h"
#include "services/AppContext.h"
#include "services/TagService.h"

#include <QColorDialog>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QListView>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

TagManagerDialog::TagManagerDialog(AppContext &context, QWidget *parent)
    : QDialog(parent)
    , m_context(context)
{
    setWindowTitle(QStringLiteral("Gestion des étiquettes"));
    setMinimumSize(380, 340);

    auto *layout = new QVBoxLayout(this);

    auto *addRow = new QHBoxLayout();
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText(QStringLiteral("Nouvelle étiquette..."));
    m_colorBtn = new QPushButton(m_color, this);
    m_colorBtn->setStyleSheet(QStringLiteral("background-color: %1; color: white;").arg(m_color));
    auto *addBtn = new QPushButton(QStringLiteral("Ajouter"), this);
    addBtn->setProperty("primary", true);

    addRow->addWidget(m_nameEdit, 1);
    addRow->addWidget(m_colorBtn);
    addRow->addWidget(addBtn);

    m_model = new TagListModel(m_context, this);
    m_listView = new QListView(this);
    m_listView->setModel(m_model);

    auto *bottomRow = new QHBoxLayout();
    auto *deleteBtn = new QPushButton(QStringLiteral("Supprimer la sélection"), this);
    deleteBtn->setProperty("danger", true);
    auto *closeButtons = new QDialogButtonBox(QDialogButtonBox::Close, this);

    bottomRow->addWidget(deleteBtn);
    bottomRow->addStretch();
    bottomRow->addWidget(closeButtons);

    layout->addLayout(addRow);
    layout->addWidget(m_listView, 1);
    layout->addLayout(bottomRow);

    connect(m_colorBtn, &QPushButton::clicked, this, [this]() {
        const QColor c = QColorDialog::getColor(QColor(m_color), this, QStringLiteral("Couleur de l'étiquette"));
        if (c.isValid()) {
            m_color = c.name();
            m_colorBtn->setText(m_color);
            m_colorBtn->setStyleSheet(QStringLiteral("background-color: %1; color: white;").arg(m_color));
        }
    });
    connect(addBtn, &QPushButton::clicked, this, &TagManagerDialog::onAdd);
    connect(deleteBtn, &QPushButton::clicked, this, &TagManagerDialog::onDelete);
    connect(closeButtons, &QDialogButtonBox::rejected, this, &QDialog::accept);
}

void TagManagerDialog::onAdd()
{
    Tag tag;
    tag.name = m_nameEdit->text().trimmed();
    tag.color = m_color;
    if (!m_context.tags().create(tag)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.tags().lastError());
        return;
    }
    m_nameEdit->clear();
}

void TagManagerDialog::onDelete()
{
    const QModelIndex idx = m_listView->currentIndex();
    if (!idx.isValid()) {
        return;
    }
    const Tag tag = m_model->tagAt(idx.row());
    if (!m_context.tags().remove(tag.id)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.tags().lastError());
    }
}
