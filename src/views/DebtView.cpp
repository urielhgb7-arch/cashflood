/**
 * @file DebtView.cpp
 * @brief Implémentation de l'interface Dettes & Créances : KPI, tableau avec jauge,
 *        règlement lié à un compte et graphique comparatif.
 * @author Groupe 08
 */

#include "views/DebtView.h"

#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/CategoryService.h"
#include "services/DebtService.h"
#include "services/SettingsService.h"
#include "utils/AppInfo.h"
#include "views/DebtBarChart.h"
#include "views/RichDateEdit.h"
#include "views/UiIcons.h"

#include <QAbstractItemView>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QSpinBox>
#include <QSplitter>
#include <QStyledItemDelegate>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QVariant>
#include <algorithm>

namespace {

enum DebtFilterMode {
    FilterAll = 0,
    FilterPayable = 1,
    FilterReceivable = 2,
    FilterSettled = 3
};

class DebtProgressDelegate : public QStyledItemDelegate
{
public:
    explicit DebtProgressDelegate(const SettingsService &settings, QObject *parent = nullptr)
        : QStyledItemDelegate(parent)
        , m_settings(settings)
    {
    }

    void paint(QPainter *painter,
               const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        if (index.column() != 4) {
            QStyledItemDelegate::paint(painter, option, index);
            return;
        }

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        if (option.state & QStyle::State_Selected) {
            painter->fillRect(option.rect, option.palette.highlight());
        }

        const double ratio = std::min(1.0, std::max(0.0, index.data(Qt::UserRole).toDouble()));
        const bool isOverdue = index.data(Qt::UserRole + 1).toBool();
        const bool isSettled = (ratio >= 0.9999);
        const bool dark = (m_settings.themeMode() == ThemeMode::Dark);

        const QRectF track(option.rect.left() + 10,
                           option.rect.center().y() - 4,
                           qMax(36, option.rect.width() - 62),
                           8);

        painter->setPen(Qt::NoPen);
        painter->setBrush(dark ? QColor(QStringLiteral("#1E293B")) : QColor(QStringLiteral("#E4E4E7")));
        painter->drawRoundedRect(track, 4, 4);

        const QColor fillCol = isSettled
                                   ? QColor(QStringLiteral("#10B981"))
                                   : (isOverdue ? QColor(QStringLiteral("#EF4444"))
                                                : QColor(QStringLiteral("#0EA5E9")));
        if (ratio > 0.0) {
            QRectF fill = track;
            fill.setWidth(qMax(6.0, track.width() * ratio));
            painter->setBrush(fillCol);
            painter->drawRoundedRect(fill, 4, 4);
        }

        painter->setPen(dark ? QColor(QStringLiteral("#E2E8F0")) : QColor(QStringLiteral("#18181B")));
        const QRectF textRect(track.right() + 6, option.rect.top(), 44, option.rect.height());
        painter->drawText(textRect,
                          Qt::AlignRight | Qt::AlignVCenter,
                          QStringLiteral("%1 %").arg(QString::number(ratio * 100.0, 'f', 0)));
        painter->restore();
    }

private:
    const SettingsService &m_settings;
};

class DebtEditDialog : public QDialog
{
public:
    DebtEditDialog(const Debt &initial, AppContext &context, QWidget *parent = nullptr)
        : QDialog(parent)
        , m_debt(initial)
        , m_context(context)
        , m_isCreate(initial.id == 0)
    {
        setWindowTitle(initial.id > 0 ? QStringLiteral("Modifier la dette / créance")
                                      : QStringLiteral("Nouveau prêt / dette / créance"));
        setMinimumWidth(470);

        auto *layout = new QVBoxLayout(this);
        auto *form = new QFormLayout();

        m_titleEdit = new QLineEdit(initial.title, this);
        m_titleEdit->setPlaceholderText(QStringLiteral("Ex. Prêt matériel, Emprunt bancaire..."));

        m_counterpartyEdit = new QLineEdit(initial.counterparty, this);
        m_counterpartyEdit->setPlaceholderText(QStringLiteral("Banque, fournisseur, proche..."));

        m_kindCombo = new QComboBox(this);
        m_kindCombo->addItem(QStringLiteral("Je dois (Emprunt / Dette à payer)"), static_cast<int>(DebtKind::Payable));
        m_kindCombo->addItem(QStringLiteral("On me doit (Prêt accordé / Créance)"), static_cast<int>(DebtKind::Receivable));
        m_kindCombo->setCurrentIndex(initial.kind == DebtKind::Receivable ? 1 : 0);

        m_totalSpin = new QSpinBox(this);
        m_totalSpin->setRange(1, 2000000000);
        m_totalSpin->setSingleStep(5000);
        m_totalSpin->setSuffix(QStringLiteral(" XOF"));
        m_totalSpin->setValue(initial.totalAmount > 0 ? static_cast<int>(initial.totalAmount) : 50000);

        m_paidSpin = new QSpinBox(this);
        m_paidSpin->setRange(0, 2000000000);
        m_paidSpin->setSingleStep(5000);
        m_paidSpin->setSuffix(QStringLiteral(" XOF"));
        m_paidSpin->setValue(static_cast<int>(qMax<qint64>(0, initial.paidAmount)));

        m_hasDueCheck = new QCheckBox(QStringLiteral("Définir une date d'échéance"), this);
        m_hasDueCheck->setChecked(initial.dueDate.isValid() || initial.id == 0);

        m_dueEdit = new RichDateEdit(initial.dueDate.isValid() ? initial.dueDate : QDate::currentDate().addDays(30), this);
        m_dueEdit->setEnabled(m_hasDueCheck->isChecked());
        connect(m_hasDueCheck, &QCheckBox::toggled, m_dueEdit, &QWidget::setEnabled);

        m_notesEdit = new QTextEdit(initial.notes, this);
        m_notesEdit->setMaximumHeight(68);
        m_notesEdit->setPlaceholderText(QStringLiteral("Modalités, mensualités, notes..."));

        form->addRow(QStringLiteral("Libellé :"), m_titleEdit);
        form->addRow(QStringLiteral("Tiers / Organisme :"), m_counterpartyEdit);
        form->addRow(QStringLiteral("Nature :"), m_kindCombo);
        form->addRow(QStringLiteral("Montant total :"), m_totalSpin);
        form->addRow(QStringLiteral("Déjà réglé :"), m_paidSpin);
        form->addRow(QString(), m_hasDueCheck);
        form->addRow(QStringLiteral("Échéance :"), m_dueEdit);

        if (m_isCreate) {
            const QList<Account> accounts = m_context.accounts().findAll();
            m_impactCombo = new QComboBox(this);
            m_impactCombo->addItem(QStringLiteral("Créditer un compte (l'argent tombe dans le compte)"),
                                   static_cast<int>(DebtInitialImpact::CreditAccount));
            m_impactCombo->addItem(QStringLiteral("Débiter un compte comme dépense (l'argent sort)"),
                                   static_cast<int>(DebtInitialImpact::ExpenseAccount));
            m_impactCombo->addItem(QStringLiteral("Suivi seul (aucun mouvement de compte)"),
                                   static_cast<int>(DebtInitialImpact::None));

            const DebtInitialImpact defaultImp = accounts.isEmpty()
                                                     ? DebtInitialImpact::None
                                                     : (initial.kind == DebtKind::Receivable
                                                            ? DebtInitialImpact::ExpenseAccount
                                                            : DebtInitialImpact::CreditAccount);
            m_impactCombo->setCurrentIndex(m_impactCombo->findData(static_cast<int>(defaultImp)));

            m_accountCombo = new QComboBox(this);
            for (const Account &acc : accounts) {
                const qint64 bal = m_context.accounts().balanceOf(acc.id);
                m_accountCombo->addItem(
                    QStringLiteral("%1 (%2)").arg(acc.name, AppInfo::formatAmount(bal, acc.currency)),
                    acc.id);
            }

            m_categoryCombo = new QComboBox(this);
            refreshCategoryCombo();
            syncImpactControls();

            connect(m_kindCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this]() {
                if (!m_impactTouched && !m_context.accounts().findAll().isEmpty()) {
                    const auto k = static_cast<DebtKind>(m_kindCombo->currentData().toInt());
                    const DebtInitialImpact def = (k == DebtKind::Receivable)
                                                      ? DebtInitialImpact::ExpenseAccount
                                                      : DebtInitialImpact::CreditAccount;
                    m_impactCombo->setCurrentIndex(m_impactCombo->findData(static_cast<int>(def)));
                }
            });
            connect(m_impactCombo, qOverload<int>(&QComboBox::activated), this, [this]() {
                m_impactTouched = true;
            });
            connect(m_impactCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this]() {
                refreshCategoryCombo();
                syncImpactControls();
            });

            form->addRow(QStringLiteral("Flux sur compte :"), m_impactCombo);
            form->addRow(QStringLiteral("Compte concerné :"), m_accountCombo);
            form->addRow(QStringLiteral("Catégorie :"), m_categoryCombo);
        }

        form->addRow(QStringLiteral("Notes :"), m_notesEdit);

        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
            if (m_titleEdit->text().trimmed().isEmpty()) {
                QMessageBox::warning(this, QStringLiteral("Champ requis"),
                                     QStringLiteral("Veuillez saisir un libellé."));
                return;
            }
            if (m_paidSpin->value() > m_totalSpin->value()) {
                QMessageBox::warning(this, QStringLiteral("Montant invalide"),
                                     QStringLiteral("Le montant déjà réglé ne peut dépasser le total."));
                return;
            }
            if (m_isCreate) {
                const DebtInitialImpact imp = initialImpact();
                if (imp != DebtInitialImpact::None && m_accountCombo->count() == 0) {
                    QMessageBox::warning(
                        this,
                        QStringLiteral("Aucun compte disponible"),
                        QStringLiteral("Créez d'abord un compte ou sélectionnez 'Suivi seul'."));
                    return;
                }
                if (imp == DebtInitialImpact::ExpenseAccount) {
                    qint64 available = 0;
                    const qint64 amt = m_totalSpin->value();
                    if (!m_context.accounts().canAfford(accountId(), amt, 0, &available)) {
                        QMessageBox::warning(
                            this,
                            QStringLiteral("Solde insuffisant"),
                            QStringLiteral("Ce compte dispose de %1 : impossible de débiter %2 en dépense sans rendre le solde négatif.")
                                .arg(AppInfo::formatAmount(available), AppInfo::formatAmount(amt)));
                        return;
                    }
                }
            }
            accept();
        });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

        layout->addLayout(form);
        layout->addWidget(buttons);
    }

    Debt result() const
    {
        Debt d = m_debt;
        d.title = m_titleEdit->text().trimmed();
        d.counterparty = m_counterpartyEdit->text().trimmed();
        d.kind = static_cast<DebtKind>(m_kindCombo->currentData().toInt());
        d.totalAmount = m_totalSpin->value();
        d.paidAmount = m_paidSpin->value();
        if (!d.createdDate.isValid()) {
            d.createdDate = QDate::currentDate();
        }
        d.dueDate = m_hasDueCheck->isChecked() ? m_dueEdit->date() : QDate();
        d.notes = m_notesEdit->toPlainText().trimmed();
        return d;
    }

    DebtInitialImpact initialImpact() const
    {
        if (!m_isCreate || m_impactCombo == nullptr) {
            return DebtInitialImpact::None;
        }
        return static_cast<DebtInitialImpact>(m_impactCombo->currentData().toInt());
    }

    int accountId() const
    {
        if (!m_isCreate || m_accountCombo == nullptr || initialImpact() == DebtInitialImpact::None) {
            return 0;
        }
        return m_accountCombo->currentData().toInt();
    }

    int categoryId() const
    {
        if (!m_isCreate || m_categoryCombo == nullptr) {
            return 1;
        }
        return qMax(1, m_categoryCombo->currentData().toInt());
    }

private:
    void syncImpactControls()
    {
        const bool active = (initialImpact() != DebtInitialImpact::None) && (m_accountCombo->count() > 0);
        m_accountCombo->setEnabled(active);
        m_categoryCombo->setEnabled(active);
    }

    void refreshCategoryCombo()
    {
        if (m_categoryCombo == nullptr) {
            return;
        }
        const int prev = m_categoryCombo->currentData().toInt();
        const DebtInitialImpact imp = initialImpact();
        m_categoryCombo->clear();
        for (const Category &cat : m_context.categories().findAll()) {
            const bool compatible =
                (cat.kind == CategoryKind::Both)
                || (imp == DebtInitialImpact::CreditAccount && cat.kind == CategoryKind::Income)
                || (imp == DebtInitialImpact::ExpenseAccount && cat.kind == CategoryKind::Expense);
            if (compatible) {
                m_categoryCombo->addItem(cat.name, cat.id);
            }
        }
        const int idx = m_categoryCombo->findData(prev);
        if (idx >= 0) {
            m_categoryCombo->setCurrentIndex(idx);
        }
    }

    Debt m_debt;
    AppContext &m_context;
    bool m_isCreate = true;
    bool m_impactTouched = false;
    QLineEdit *m_titleEdit = nullptr;
    QLineEdit *m_counterpartyEdit = nullptr;
    QComboBox *m_kindCombo = nullptr;
    QSpinBox *m_totalSpin = nullptr;
    QSpinBox *m_paidSpin = nullptr;
    QCheckBox *m_hasDueCheck = nullptr;
    RichDateEdit *m_dueEdit = nullptr;
    QComboBox *m_impactCombo = nullptr;
    QComboBox *m_accountCombo = nullptr;
    QComboBox *m_categoryCombo = nullptr;
    QTextEdit *m_notesEdit = nullptr;
};

class DebtPaymentDialog : public QDialog
{
public:
    DebtPaymentDialog(const Debt &debt, AppContext &context, QWidget *parent = nullptr)
        : QDialog(parent)
    {
        const bool isPayable = (debt.kind == DebtKind::Payable);
        setWindowTitle(isPayable ? QStringLiteral("Régler une dette")
                                 : QStringLiteral("Encaisser une créance"));
        setMinimumWidth(410);

        const qint64 remaining = debt.remainingAmount();
        auto *layout = new QVBoxLayout(this);
        auto *header = new QLabel(
            QStringLiteral("<b>%1</b> (%2)<br/>Reste dû : <b>%3</b>")
                .arg(debt.title.toHtmlEscaped(),
                     debt.counterparty.isEmpty() ? QStringLiteral("Tiers") : debt.counterparty.toHtmlEscaped(),
                     AppInfo::formatAmount(remaining)),
            this);
        header->setWordWrap(true);
        layout->addWidget(header);

        auto *form = new QFormLayout();
        auto *amountRow = new QHBoxLayout();

        m_amountSpin = new QSpinBox(this);
        m_amountSpin->setRange(1, static_cast<int>(qMax<qint64>(1, remaining)));
        m_amountSpin->setSingleStep(5000);
        m_amountSpin->setSuffix(QStringLiteral(" XOF"));
        m_amountSpin->setValue(static_cast<int>(remaining));

        auto *fullBtn = new QPushButton(QStringLiteral("Tout solder"), this);
        connect(fullBtn, &QPushButton::clicked, this, [this, remaining]() {
            m_amountSpin->setValue(static_cast<int>(remaining));
        });

        amountRow->addWidget(m_amountSpin, 1);
        amountRow->addWidget(fullBtn);

        const QList<Account> accounts = context.accounts().findAll();
        m_linkAccountCheck = new QCheckBox(
            isPayable ? QStringLiteral("Débiter automatiquement un compte (créer dépense)")
                      : QStringLiteral("Créditer automatiquement un compte (créer revenu)"),
            this);
        m_linkAccountCheck->setEnabled(!accounts.isEmpty());
        m_linkAccountCheck->setChecked(!accounts.isEmpty());

        m_accountCombo = new QComboBox(this);
        for (const Account &acc : accounts) {
            m_accountCombo->addItem(acc.name, acc.id);
        }
        m_accountCombo->setEnabled(m_linkAccountCheck->isChecked());

        m_categoryCombo = new QComboBox(this);
        for (const Category &cat : context.categories().findAll()) {
            m_categoryCombo->addItem(cat.name, cat.id);
        }
        m_categoryCombo->setEnabled(m_linkAccountCheck->isChecked());

        m_dateEdit = new RichDateEdit(QDate::currentDate(), this);
        m_dateEdit->setEnabled(m_linkAccountCheck->isChecked());

        connect(m_linkAccountCheck, &QCheckBox::toggled, this, [this](bool on) {
            m_accountCombo->setEnabled(on);
            m_categoryCombo->setEnabled(on);
            m_dateEdit->setEnabled(on);
        });

        form->addRow(QStringLiteral("Montant :"), amountRow);
        form->addRow(QString(), m_linkAccountCheck);
        form->addRow(QStringLiteral("Compte :"), m_accountCombo);
        form->addRow(QStringLiteral("Catégorie :"), m_categoryCombo);
        form->addRow(QStringLiteral("Date :"), m_dateEdit);

        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

        layout->addLayout(form);
        layout->addWidget(buttons);
    }

    qint64 amount() const { return m_amountSpin->value(); }
    int accountId() const { return m_linkAccountCheck->isChecked() ? m_accountCombo->currentData().toInt() : 0; }
    int categoryId() const { return m_categoryCombo->currentData().toInt(); }
    QDate date() const { return m_dateEdit->date(); }

private:
    QSpinBox *m_amountSpin = nullptr;
    QCheckBox *m_linkAccountCheck = nullptr;
    QComboBox *m_accountCombo = nullptr;
    QComboBox *m_categoryCombo = nullptr;
    RichDateEdit *m_dateEdit = nullptr;
};

} // namespace

DebtView::DebtView(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(14);

    // En-tête + Actions principales
    auto *header = new QHBoxLayout();
    auto *titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    auto *title = new QLabel(QStringLiteral("Dettes & Créances"), this);
    title->setProperty("pageTitle", true);
    auto *subtitle = new QLabel(
        QStringLiteral("Suivez ce que vous devez, ce qu'on vous doit et réglez vos échéances en 1 clic."), this);
    subtitle->setProperty("pageSubtitle", true);
    titleCol->addWidget(title);
    titleCol->addWidget(subtitle);

    auto *addBtn = new QPushButton(QStringLiteral("+ Nouvelle dette"), this);
    addBtn->setProperty("primary", true);
    addBtn->setCursor(Qt::PointingHandCursor);

    m_settleBtn = new QPushButton(QStringLiteral("Régler / Encaisser"), this);
    m_settleBtn->setCursor(Qt::PointingHandCursor);

    m_editBtn = new QPushButton(QStringLiteral("Modifier"), this);
    m_editBtn->setCursor(Qt::PointingHandCursor);

    m_deleteBtn = new QPushButton(QStringLiteral("Supprimer"), this);
    m_deleteBtn->setProperty("danger", true);
    m_deleteBtn->setCursor(Qt::PointingHandCursor);

    header->addLayout(titleCol, 1);
    header->addWidget(addBtn);
    header->addWidget(m_settleBtn);
    header->addWidget(m_editBtn);
    header->addWidget(m_deleteBtn);

    // 3 Cartes KPI
    auto *kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(12);

    auto makeKpi = [this](const QString &cap, const char *valProp, QLabel *&valOut, QLabel *&subOut) {
        auto *card = new QFrame(this);
        card->setProperty("kpiCard", true);
        auto *lay = new QVBoxLayout(card);
        lay->setContentsMargins(16, 12, 16, 12);
        lay->setSpacing(3);
        auto *t = new QLabel(cap, card);
        t->setProperty("kpiTitle", true);
        valOut = new QLabel(QStringLiteral("0 XOF"), card);
        valOut->setProperty("kpiValue", valProp);
        subOut = new QLabel(QStringLiteral("0 active(s)"), card);
        subOut->setProperty("muted", true);
        lay->addWidget(t);
        lay->addWidget(valOut);
        lay->addWidget(subOut);
        return card;
    };

    kpiRow->addWidget(makeKpi(QStringLiteral("DETTES À PAYER (RESTE)"), "expense", m_payableLabel, m_payableSub), 1);
    kpiRow->addWidget(makeKpi(QStringLiteral("CRÉANCES À RECEVOIR"), "income", m_receivableLabel, m_receivableSub), 1);
    kpiRow->addWidget(makeKpi(QStringLiteral("CUMUL DÉJÀ RÉGLÉ"), "true", m_settledLabel, m_overdueSub), 1);

    // Barre de filtres + recherche
    auto *filterBar = new QFrame(this);
    filterBar->setProperty("card", true);
    auto *filterLay = new QHBoxLayout(filterBar);
    filterLay->setContentsMargins(12, 8, 12, 8);
    filterLay->setSpacing(6);

    m_filterGroup = new QButtonGroup(this);
    m_filterGroup->setExclusive(true);
    const QStringList filterNames = {
        QStringLiteral("Toutes"),
        QStringLiteral("À payer"),
        QStringLiteral("À recevoir"),
        QStringLiteral("Soldées")
    };
    for (int i = 0; i < filterNames.size(); ++i) {
        auto *pill = new QPushButton(filterNames.at(i), filterBar);
        pill->setCheckable(true);
        pill->setProperty("segment", true);
        pill->setCursor(Qt::PointingHandCursor);
        if (i == 0) {
            pill->setChecked(true);
        }
        m_filterGroup->addButton(pill, i);
        filterLay->addWidget(pill);
    }

    filterLay->addStretch();
    m_searchEdit = new QLineEdit(filterBar);
    m_searchEdit->setPlaceholderText(QStringLiteral("Rechercher un tiers ou un libellé..."));
    m_searchEdit->setMinimumWidth(240);
    filterLay->addWidget(m_searchEdit);

    // Contenu : Tableau (gauche) + Graphique Dettes (droite)
    auto *splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setChildrenCollapsible(false);

    auto *tableCard = new QFrame(splitter);
    tableCard->setProperty("card", true);
    auto *tableLay = new QVBoxLayout(tableCard);
    tableLay->setContentsMargins(8, 8, 8, 8);

    m_table = new QTableWidget(tableCard);
    m_table->setColumnCount(6);
    m_table->setHorizontalHeaderLabels({
        QStringLiteral("Libellé"),
        QStringLiteral("Tiers"),
        QStringLiteral("Nature"),
        QStringLiteral("Reste / Total"),
        QStringLiteral("Progression"),
        QStringLiteral("Échéance")
    });
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setMouseTracking(true);
    m_table->viewport()->setMouseTracking(true);
    m_table->setCursor(Qt::PointingHandCursor);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Fixed);
    m_table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    m_table->setColumnWidth(4, 145);
    m_table->setItemDelegateForColumn(4, new DebtProgressDelegate(m_context.settings(), m_table));
    tableLay->addWidget(m_table);

    auto *chartCard = new QFrame(splitter);
    chartCard->setProperty("card", true);
    auto *chartLay = new QVBoxLayout(chartCard);
    chartLay->setContentsMargins(10, 10, 10, 10);
    m_chart = new DebtBarChart(chartCard);
    chartLay->addWidget(m_chart);

    splitter->addWidget(tableCard);
    splitter->addWidget(chartCard);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);

    layout->addLayout(header);
    layout->addLayout(kpiRow);
    layout->addWidget(filterBar);

    // Optimiseur de remboursement (Boule de neige vs Echeance urgente + Garde-fou Decouvert)
    auto *optCard = new QFrame(this);
    optCard->setProperty("card", true);
    auto *optLay = new QHBoxLayout(optCard);
    optLay->setContentsMargins(12, 8, 12, 8);
    optLay->setSpacing(8);
    m_optModeGroup = new QButtonGroup(this);
    m_optModeGroup->setExclusive(true);
    auto *snowBtn = new QPushButton(QStringLiteral("Boule de neige"), optCard);
    snowBtn->setCheckable(true);
    snowBtn->setChecked(true);
    snowBtn->setProperty("segment", true);
    snowBtn->setCursor(Qt::PointingHandCursor);
    auto *urgBtn = new QPushButton(QStringLiteral("Échéance urgente"), optCard);
    urgBtn->setCheckable(true);
    urgBtn->setProperty("segment", true);
    urgBtn->setCursor(Qt::PointingHandCursor);
    m_optModeGroup->addButton(snowBtn, 0);
    m_optModeGroup->addButton(urgBtn, 1);
    m_optimizerLabel = new QLabel(optCard);
    m_optimizerLabel->setWordWrap(true);
    optLay->addWidget(snowBtn);
    optLay->addWidget(urgBtn);
    optLay->addWidget(m_optimizerLabel, 1);

    layout->addWidget(optCard);
    layout->addWidget(splitter, 1);

    connect(m_optModeGroup, qOverload<int>(&QButtonGroup::buttonClicked), this, &DebtView::updateOptimizer);

    connect(addBtn, &QPushButton::clicked, this, &DebtView::onAddDebt);
    connect(m_settleBtn, &QPushButton::clicked, this, &DebtView::onSettleDebt);
    connect(m_editBtn, &QPushButton::clicked, this, &DebtView::onEditDebt);
    connect(m_deleteBtn, &QPushButton::clicked, this, &DebtView::onDeleteDebt);
    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &DebtView::updateActionButtons);
    connect(m_table, &QTableWidget::doubleClicked, this, &DebtView::onSettleDebt);
    connect(m_filterGroup, qOverload<int>(&QButtonGroup::buttonClicked), this, &DebtView::refresh);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &DebtView::refresh);

    connect(&m_context.debts(), &DebtService::debtsChanged, this, &DebtView::refresh);
    connect(&m_context, &AppContext::dataReset, this, &DebtView::refresh);
    connect(&m_context.settings(), &SettingsService::themeModeChanged,
            this, [this](ThemeMode mode) { m_chart->applyTheme(mode); });

    refresh();
}

void DebtView::refresh()
{
    const DebtSummary s = m_context.debts().summary();
    m_payableLabel->setText(AppInfo::formatAmount(s.totalPayableRemaining));
    m_payableSub->setText(QStringLiteral("%1 dette(s) en cours").arg(s.activePayableCount));
    m_receivableLabel->setText(AppInfo::formatAmount(s.totalReceivableRemaining));
    m_receivableSub->setText(QStringLiteral("%1 créance(s) en cours").arg(s.activeReceivableCount));
    m_settledLabel->setText(AppInfo::formatAmount(s.totalSettledAmount));
    m_overdueSub->setText(s.overdueCount > 0
                              ? QStringLiteral("%1 échéance(s) en retard !").arg(s.overdueCount)
                              : QStringLiteral("Aucune échéance en retard"));

    const int filterId = m_filterGroup->checkedId();
    const QString search = m_searchEdit->text().trimmed().toLower();
    const QList<Debt> all = m_context.debts().findAll();
    m_currentDebts.clear();

    for (const Debt &d : all) {
        if (filterId == FilterPayable && d.kind != DebtKind::Payable) {
            continue;
        }
        if (filterId == FilterReceivable && d.kind != DebtKind::Receivable) {
            continue;
        }
        if (filterId == FilterSettled && !d.isSettled()) {
            continue;
        }
        if (!search.isEmpty()
            && !d.title.toLower().contains(search)
            && !d.counterparty.toLower().contains(search)) {
            continue;
        }
        m_currentDebts.append(d);
    }

    m_table->setRowCount(m_currentDebts.size());
    const QDate today = QDate::currentDate();

    for (int row = 0; row < m_currentDebts.size(); ++row) {
        const Debt &d = m_currentDebts.at(row);
        const bool overdue = d.isOverdue(today);

        auto *titleItem = new QTableWidgetItem(d.title);
        titleItem->setData(Qt::UserRole, d.id);
        auto *cpItem = new QTableWidgetItem(d.counterparty.isEmpty() ? QStringLiteral("-") : d.counterparty);
        auto *kindItem = new QTableWidgetItem(d.kind == DebtKind::Payable
                                                  ? QStringLiteral("À payer")
                                                  : QStringLiteral("À recevoir"));
        kindItem->setForeground(QBrush(QColor(d.kind == DebtKind::Payable
                                                  ? QStringLiteral("#EF4444")
                                                  : QStringLiteral("#10B981"))));

        auto *amtItem = new QTableWidgetItem(
            QStringLiteral("%1 / %2").arg(AppInfo::formatAmount(d.remainingAmount(), QString()),
                                          AppInfo::formatAmount(d.totalAmount)));
        amtItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        auto *progItem = new QTableWidgetItem();
        progItem->setData(Qt::UserRole, d.progressRatio());
        progItem->setData(Qt::UserRole + 1, overdue);

        QString dueText = QStringLiteral("Sans échéance");
        if (d.isSettled()) {
            dueText = QStringLiteral("Soldée");
        } else if (d.dueDate.isValid()) {
            dueText = overdue
                          ? QStringLiteral("%1 (En retard)").arg(d.dueDate.toString(QStringLiteral("dd/MM/yyyy")))
                          : d.dueDate.toString(QStringLiteral("dd/MM/yyyy"));
        }
        auto *dueItem = new QTableWidgetItem(dueText);
        if (overdue) {
            dueItem->setForeground(QBrush(QColor(QStringLiteral("#EF4444"))));
        }

        const QString rowTip = QStringLiteral("%1 (%2) : reste %3. Cliquez pour selectionner, double-cliquez pour regler.")
                                   .arg(d.title,
                                        d.counterparty.isEmpty() ? QStringLiteral("tiers") : d.counterparty,
                                        AppInfo::formatAmount(d.remainingAmount()));
        titleItem->setToolTip(rowTip);
        cpItem->setToolTip(rowTip);
        kindItem->setToolTip(rowTip);
        amtItem->setToolTip(rowTip);
        progItem->setToolTip(rowTip);
        dueItem->setToolTip(rowTip);

        m_table->setItem(row, 0, titleItem);
        m_table->setItem(row, 1, cpItem);
        m_table->setItem(row, 2, kindItem);
        m_table->setItem(row, 3, amtItem);
        m_table->setItem(row, 4, progItem);
        m_table->setItem(row, 5, dueItem);
    }

    m_chart->setData(m_currentDebts);
    m_chart->applyTheme(m_context.settings().themeMode());
    updateOptimizer();
    updateActionButtons();
}

void DebtView::updateOptimizer()
{
    if (m_optimizerLabel == nullptr) {
        return;
    }
    QList<Debt> activePayables;
    for (const Debt &d : m_context.debts().findAll()) {
        if (d.kind == DebtKind::Payable && !d.isSettled()) {
            activePayables.append(d);
        }
    }
    if (activePayables.isEmpty()) {
        m_optimizerLabel->setText(QStringLiteral("Aucune dette active à optimiser : trésorerie libre."));
        return;
    }
    const bool byUrgency = (m_optModeGroup != nullptr && m_optModeGroup->checkedId() == 1);
    std::sort(activePayables.begin(), activePayables.end(), [byUrgency](const Debt &a, const Debt &b) {
        if (byUrgency) {
            if (a.dueDate.isValid() != b.dueDate.isValid()) {
                return a.dueDate.isValid();
            }
            if (a.dueDate.isValid() && a.dueDate != b.dueDate) {
                return a.dueDate < b.dueDate;
            }
        }
        return a.remainingAmount() < b.remainingAmount();
    });

    const Debt &target = activePayables.first();
    const qint64 liquid = m_context.accounts().totalBalance();
    const qint64 safetyBuffer = 50000;
    const qint64 safeExtra = qMax<qint64>(0, liquid - safetyBuffer);
    const qint64 recommendedPay = qMin(target.remainingAmount(), safeExtra);
    const QString dueInfo = target.dueDate.isValid() ? target.dueDate.toString(QStringLiteral("dd/MM/yyyy"))
                                                     : QStringLiteral("libre");

    m_optimizerLabel->setText(
        QStringLiteral("Priorité : <b>%1</b> (reste %2, éch. %3)  |  Paiement sûr sans découvert : <b>%4</b>")
            .arg(target.title.toHtmlEscaped(),
                 AppInfo::formatAmount(target.remainingAmount()),
                 dueInfo,
                 AppInfo::formatAmount(recommendedPay)));
}

int DebtView::selectedDebtId() const
{
    const auto ranges = m_table->selectedRanges();
    if (ranges.isEmpty()) {
        return 0;
    }
    const int row = ranges.first().topRow();
    if (QTableWidgetItem *item = m_table->item(row, 0)) {
        return item->data(Qt::UserRole).toInt();
    }
    return 0;
}

void DebtView::updateActionButtons()
{
    const int id = selectedDebtId();
    const bool hasSel = (id > 0);
    bool canSettle = false;
    if (hasSel) {
        for (const Debt &d : m_currentDebts) {
            if (d.id == id) {
                canSettle = !d.isSettled();
                break;
            }
        }
    }
    m_settleBtn->setEnabled(canSettle);
    m_editBtn->setEnabled(hasSel);
    m_deleteBtn->setEnabled(hasSel);
}

void DebtView::onAddDebt()
{
    DebtEditDialog dlg(Debt(), m_context, this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }
    Debt d = dlg.result();
    if (!m_context.debts().addWithInitialMovement(d, dlg.initialImpact(), dlg.accountId(), dlg.categoryId())) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.debts().lastError());
    }
}

void DebtView::onEditDebt()
{
    const int id = selectedDebtId();
    if (id <= 0) {
        return;
    }
    Debt existing;
    if (!m_context.debts().findById(id, existing)) {
        return;
    }
    DebtEditDialog dlg(existing, m_context, this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }
    if (!m_context.debts().update(dlg.result())) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.debts().lastError());
    }
}

void DebtView::onSettleDebt()
{
    const int id = selectedDebtId();
    if (id <= 0) {
        return;
    }
    Debt existing;
    if (!m_context.debts().findById(id, existing)) {
        return;
    }
    if (existing.isSettled()) {
        onEditDebt();
        return;
    }

    DebtPaymentDialog dlg(existing, m_context, this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    qint64 available = 0;
    if (existing.kind == DebtKind::Payable && dlg.accountId() > 0
        && !m_context.accounts().canAfford(dlg.accountId(), dlg.amount(), 0, &available)) {
        QMessageBox::warning(
            this,
            QStringLiteral("Solde insuffisant"),
            QStringLiteral("Ce compte dispose de %1 : impossible de régler %2 sans rendre le solde négatif.")
                .arg(AppInfo::formatAmount(available), AppInfo::formatAmount(dlg.amount())));
        return;
    }

    if (!m_context.debts().recordPayment(existing.id,
                                         dlg.amount(),
                                         dlg.accountId(),
                                         dlg.categoryId(),
                                         dlg.date())) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.debts().lastError());
    }
}

void DebtView::onDeleteDebt()
{
    const int id = selectedDebtId();
    if (id <= 0) {
        return;
    }
    if (QMessageBox::question(this,
                              QStringLiteral("Supprimer"),
                              QStringLiteral("Supprimer définitivement cette dette/créance ?"))
        != QMessageBox::Yes) {
        return;
    }
    if (!m_context.debts().remove(id)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.debts().lastError());
    }
}
