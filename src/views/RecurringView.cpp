/**
 * @file RecurringView.cpp
 * @brief Implémentation soignée de la vue des transactions récurrentes (B5).
 * @author Groupe 08
 */

#include "views/RecurringView.h"

#include "qtmodels/RecurringTableModel.h"
#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/RecurrenceService.h"
#include "utils/AppInfo.h"
#include "views/RecurringDialog.h"
#include "views/UiIcons.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>
#include <QVariant>

RecurringView::RecurringView(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(14);

    auto *headerRow = new QHBoxLayout();
    auto *titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    auto *title = new QLabel(QStringLiteral("Récurrences"), this);
    title->setProperty("pageTitle", true);
    auto *subtitle = new QLabel(QStringLiteral("Automatisez loyers, salaires et abonnements avec génération à l'échéance."), this);
    subtitle->setProperty("pageSubtitle", true);
    titleCol->addWidget(title);
    titleCol->addWidget(subtitle);

    auto *generateBtn = new QPushButton(QStringLiteral("Générer les échéances dues"), this);
    generateBtn->setCursor(Qt::PointingHandCursor);
    auto *editBtn = new QPushButton(QStringLiteral("Modifier"), this);
    editBtn->setCursor(Qt::PointingHandCursor);
    auto *deleteBtn = new QPushButton(QStringLiteral("Supprimer"), this);
    deleteBtn->setProperty("danger", true);
    deleteBtn->setCursor(Qt::PointingHandCursor);
    auto *addBtn = new QPushButton(QStringLiteral("  Nouvelle récurrence"), this);
    addBtn->setProperty("primary", true);
    addBtn->setIcon(UiIcons::icon(UiIcons::Kind::Plus, QColor(Qt::white), 16));
    addBtn->setCursor(Qt::PointingHandCursor);

    headerRow->addLayout(titleCol, 1);
    headerRow->addWidget(generateBtn);
    headerRow->addWidget(editBtn);
    headerRow->addWidget(deleteBtn);
    headerRow->addWidget(addBtn);

    m_model = new RecurringTableModel(m_context, this);
    auto *tableCard = new QFrame(this);
    tableCard->setProperty("card", true);
    auto *tableCardLay = new QVBoxLayout(tableCard);
    tableCardLay->setContentsMargins(10, 10, 10, 10);

    m_table = new QTableView(tableCard);
    m_table->setStyleSheet(QStringLiteral("QTableView { border: none; background: transparent; }"));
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
    tableCardLay->addWidget(m_table);

    m_radarLabel = new QLabel(this);
    m_radarLabel->setWordWrap(true);
    m_radarLabel->setProperty("alertState", QStringLiteral("ok"));

    layout->addLayout(headerRow);
    layout->addWidget(m_radarLabel);
    layout->addWidget(tableCard, 1);

    connect(m_model, &QAbstractItemModel::modelReset, this, &RecurringView::updateRadar);
    connect(&m_context.recurrences(), &RecurrenceService::recurringChanged, this, &RecurringView::updateRadar);
    updateRadar();

    connect(addBtn, &QPushButton::clicked, this, &RecurringView::onAdd);
    connect(editBtn, &QPushButton::clicked, this, &RecurringView::onEdit);
    connect(deleteBtn, &QPushButton::clicked, this, &RecurringView::onDelete);
    connect(generateBtn, &QPushButton::clicked, this, &RecurringView::onGenerateDue);
    connect(m_table, &QTableView::doubleClicked, this, &RecurringView::onEdit);

    auto syncSelection = [this, editBtn, deleteBtn]() {
        const bool hasSel = m_table->currentIndex().isValid();
        editBtn->setEnabled(hasSel);
        deleteBtn->setEnabled(hasSel);
    };
    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged, this, syncSelection);
    connect(m_model, &QAbstractItemModel::modelReset, this, syncSelection);
    syncSelection();
}

void RecurringView::onAdd()
{
    if (m_context.accounts().findAll().isEmpty()) {
        QMessageBox::information(this,
                                 QStringLiteral("Aucun compte"),
                                 QStringLiteral("Créez d'abord au moins un compte."));
        return;
    }

    RecurringDialog dlg(m_context, RecurringTransaction(), this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    RecurringTransaction rec = dlg.result();
    if (!m_context.recurrences().create(rec)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.recurrences().lastError());
    }
}

void RecurringView::onEdit()
{
    const QModelIndex idx = m_table->currentIndex();
    if (!idx.isValid()) {
        return;
    }

    RecurringDialog dlg(m_context, m_model->recurringAt(idx.row()), this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    if (!m_context.recurrences().update(dlg.result())) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.recurrences().lastError());
    }
}

void RecurringView::onDelete()
{
    const QModelIndex idx = m_table->currentIndex();
    if (!idx.isValid()) {
        return;
    }

    const RecurringTransaction rec = m_model->recurringAt(idx.row());
    if (QMessageBox::question(this,
                              QStringLiteral("Supprimer la récurrence"),
                              QStringLiteral("Supprimer '%1' ? Les transactions déjà générées seront conservées.")
                                  .arg(rec.description))
        != QMessageBox::Yes) {
        return;
    }

    if (!m_context.recurrences().remove(rec.id)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.recurrences().lastError());
    }
}

void RecurringView::onGenerateDue()
{
    const int count = m_context.recurrences().generateDue(QDate::currentDate());
    QMessageBox::information(this,
                             QStringLiteral("Échéances générées"),
                             QStringLiteral("%1 transaction(s) récurrente(s) créée(s).").arg(count));
}

void RecurringView::updateRadar()
{
    if (m_radarLabel == nullptr) {
        return;
    }
    qint64 annualOut = 0;
    qint64 annualIn = 0;
    int activeSubs = 0;
    int dueSoon = 0;
    const QDate today = QDate::currentDate();

    for (const RecurringTransaction &r : m_context.recurrences().findAll()) {
        if (!r.active) {
            continue;
        }
        qint64 mult = 12;
        if (r.frequency == RecurrenceFrequency::Daily) {
            mult = 365;
        } else if (r.frequency == RecurrenceFrequency::Weekly) {
            mult = 52;
        } else if (r.frequency == RecurrenceFrequency::Yearly) {
            mult = 1;
        }
        if (r.kind == TransactionKind::Expense) {
            annualOut += r.amount * mult;
            ++activeSubs;
        } else {
            annualIn += r.amount * mult;
        }
        if (r.nextDue.isValid() && r.nextDue <= today.addDays(7)) {
            ++dueSoon;
        }
    }

    m_radarLabel->setText(
        QStringLiteral("Radar Abonnements : %1 charge(s) active(s)  |  Coût mensuel moyen : <b>%2</b>  |  Coût annuel projeté : <b>%3</b>  |  Échéances sous 7 j : <b>%4</b>")
            .arg(activeSubs)
            .arg(AppInfo::formatAmount(annualOut / 12), AppInfo::formatAmount(annualOut))
            .arg(dueSoon));
}
