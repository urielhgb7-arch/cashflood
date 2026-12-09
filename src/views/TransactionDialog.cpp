/**
 * @file TransactionDialog.cpp
 * @brief Implémentation du dialogue modernisé de transaction (switch glissant, tags pastilles).
 * @author Groupe 08
 */

#include "views/TransactionDialog.h"

#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/CategoryService.h"
#include "services/SettingsService.h"
#include "services/StatisticsService.h"
#include "services/TagService.h"
#include "utils/AppInfo.h"
#include "views/RichDateEdit.h"

#include <QAbstractSpinBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QEasingCurve>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QtMath>

/**
 * @brief Switch segmenté Dépense / Revenu réagissant au clic ET au glisser horizontal.
 */
class KindSliderWidget : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(qreal thumbPos READ thumbPos WRITE setThumbPos)

public:
    explicit KindSliderWidget(TransactionKind initialKind, QWidget *parent = nullptr)
        : QWidget(parent)
        , m_kind(initialKind)
        , m_thumbPos(initialKind == TransactionKind::Income ? 1.0 : 0.0)
        , m_anim(new QPropertyAnimation(this, "thumbPos", this))
    {
        setFixedHeight(42);
        setCursor(Qt::PointingHandCursor);
        setToolTip(QStringLiteral("Cliquez ou faites glisser pour basculer Dépense / Revenu"));
        m_anim->setDuration(240);
        m_anim->setEasingCurve(QEasingCurve::OutBack);
    }

    TransactionKind kind() const { return m_kind; }

    qreal thumbPos() const { return m_thumbPos; }
    void setThumbPos(qreal p)
    {
        m_thumbPos = qBound<qreal>(0.0, p, 1.0);
        update();
    }

    void setKind(TransactionKind k, bool animate = true)
    {
        const bool changed = (k != m_kind);
        m_kind = k;
        const qreal target = (k == TransactionKind::Income) ? 1.0 : 0.0;
        if (animate) {
            m_anim->stop();
            m_anim->setStartValue(m_thumbPos);
            m_anim->setEndValue(target);
            m_anim->start();
        } else {
            setThumbPos(target);
        }
        if (changed) {
            emit kindChanged(m_kind);
        }
    }

signals:
    void kindChanged(TransactionKind kind);

protected:
    void mousePressEvent(QMouseEvent *e) override
    {
        if (e->button() == Qt::LeftButton) {
            m_dragging = true;
            m_dragStartX = e->pos().x();
            m_startPos = m_thumbPos;
            m_anim->stop();
        }
    }

    void mouseMoveEvent(QMouseEvent *e) override
    {
        if (!m_dragging) {
            return;
        }
        const qreal span = qMax(1.0, width() / 2.0);
        const qreal delta = static_cast<qreal>(e->pos().x() - m_dragStartX) / span;
        setThumbPos(m_startPos + delta);
    }

    void mouseReleaseEvent(QMouseEvent *e) override
    {
        if (!m_dragging) {
            return;
        }
        m_dragging = false;
        if (qAbs(e->pos().x() - m_dragStartX) > 6) {
            setKind(m_thumbPos >= 0.5 ? TransactionKind::Income : TransactionKind::Expense, true);
        } else {
            setKind(e->pos().x() >= width() / 2 ? TransactionKind::Income : TransactionKind::Expense, true);
        }
    }

    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event)
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const QRectF r = rect().adjusted(1, 1, -1, -1);
        p.setBrush(QColor(QStringLiteral("#E5E6DD")));
        p.setPen(QPen(QColor(QStringLiteral("#CFD2C4")), 1.0));
        p.drawRoundedRect(r, 10.0, 10.0);

        const qreal halfW = (r.width() - 6.0) / 2.0;
        const qreal thumbX = r.left() + 3.0 + halfW * m_thumbPos;
        const QRectF thumbRect(thumbX, r.top() + 3.0, halfW, r.height() - 6.0);

        const QColor expFill(QStringLiteral("#FEE2E2"));
        const QColor incFill(QStringLiteral("#DCFCE7"));
        const QColor thumbFill(
            qRound(expFill.red() + (incFill.red() - expFill.red()) * m_thumbPos),
            qRound(expFill.green() + (incFill.green() - expFill.green()) * m_thumbPos),
            qRound(expFill.blue() + (incFill.blue() - expFill.blue()) * m_thumbPos));

        const QColor borderCol = (m_thumbPos >= 0.5) ? QColor(QStringLiteral("#22C55E")) : QColor(QStringLiteral("#EF4444"));
        p.setBrush(thumbFill);
        p.setPen(QPen(borderCol, 1.2));
        p.drawRoundedRect(thumbRect, 8.0, 8.0);

        QFont f = font();
        f.setBold(true);
        p.setFont(f);

        const QRectF leftHalf(r.left() + 3.0, r.top(), halfW, r.height());
        const QRectF rightHalf(r.left() + 3.0 + halfW, r.top(), halfW, r.height());

        p.setPen(m_thumbPos < 0.5 ? QColor(QStringLiteral("#B91C1C")) : QColor(QStringLiteral("#5B6050")));
        p.drawText(leftHalf, Qt::AlignCenter, QStringLiteral("Dépense"));

        p.setPen(m_thumbPos >= 0.5 ? QColor(QStringLiteral("#15803D")) : QColor(QStringLiteral("#5B6050")));
        p.drawText(rightHalf, Qt::AlignCenter, QStringLiteral("Revenu"));
    }

private:
    TransactionKind m_kind;
    qreal m_thumbPos = 0.0;
    bool m_dragging = false;
    int m_dragStartX = 0;
    qreal m_startPos = 0.0;
    QPropertyAnimation *m_anim = nullptr;
};

TransactionDialog::TransactionDialog(AppContext &context,
                                     const Transaction &transaction,
                                     QWidget *parent)
    : QDialog(parent)
    , m_context(context)
    , m_initial(transaction)
{
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setWindowTitle(transaction.id > 0 ? QStringLiteral("Modifier la transaction")
                                      : QStringLiteral("Nouvelle transaction"));
    setMinimumWidth(450);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(12);
    mainLayout->setContentsMargins(18, 16, 18, 16);

    m_kindSlider = new KindSliderWidget(m_initial.kind, this);
    mainLayout->addWidget(m_kindSlider);

    auto *form = new QFormLayout();
    form->setSpacing(10);

    m_accountCombo = new QComboBox(this);
    for (const Account &acc : m_context.accounts().findAll()) {
        m_accountCombo->addItem(acc.name, acc.id);
    }
    if (m_initial.accountId > 0) {
        const int idx = m_accountCombo->findData(m_initial.accountId);
        if (idx >= 0) {
            m_accountCombo->setCurrentIndex(idx);
        }
    }

    m_categoryCombo = new QComboBox(this);

    m_amountSpin = new QSpinBox(this);
    m_amountSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_amountSpin->setRange(0, 1000000000);
    m_amountSpin->setSingleStep(500);
    m_amountSpin->setSuffix(QStringLiteral(" XOF"));
    m_amountSpin->setValue(static_cast<int>(m_initial.amount));

    m_dateEdit = new RichDateEdit(m_initial.date.isValid() ? m_initial.date : QDate::currentDate(), this);

    m_descriptionEdit = new QLineEdit(m_initial.description, this);
    m_descriptionEdit->setPlaceholderText(QStringLiteral("Ex. Courses, loyer, salaire..."));

    auto *chipsHost = new QWidget(this);
    auto *chipsGrid = new QGridLayout(chipsHost);
    chipsGrid->setContentsMargins(0, 2, 0, 2);
    chipsGrid->setSpacing(6);
    const QList<Tag> tags = m_context.tags().findAll();
    for (int i = 0; i < tags.size(); ++i) {
        const Tag &tag = tags.at(i);
        auto *chip = new QPushButton(tag.name, chipsHost);
        chip->setProperty("chipToggle", true);
        chip->setCheckable(true);
        chip->setChecked(m_initial.tagIds.contains(tag.id));
        chip->setProperty("tagId", tag.id);
        chip->setCursor(Qt::PointingHandCursor);
        m_tagChips.append(chip);
        chipsGrid->addWidget(chip, i / 4, i % 4);
    }

    form->addRow(QStringLiteral("Compte :"), m_accountCombo);
    form->addRow(QStringLiteral("Catégorie :"), m_categoryCombo);
    form->addRow(QStringLiteral("Montant :"), m_amountSpin);
    form->addRow(QStringLiteral("Date :"), m_dateEdit);
    form->addRow(QStringLiteral("Description :"), m_descriptionEdit);
    if (!m_tagChips.isEmpty()) {
        form->addRow(QStringLiteral("Étiquettes :"), chipsHost);
    }

    auto *buttons = new QDialogButtonBox(this);
    QPushButton *saveBtn = buttons->addButton(QStringLiteral("Enregistrer"), QDialogButtonBox::AcceptRole);
    saveBtn->setProperty("primary", true);
    buttons->addButton(QStringLiteral("Annuler"), QDialogButtonBox::RejectRole);
    connect(buttons, &QDialogButtonBox::accepted, this, &TransactionDialog::onSaveClicked);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    m_balanceHintLabel = new QLabel(this);
    m_balanceHintLabel->setWordWrap(true);

    mainLayout->addLayout(form);
    mainLayout->addWidget(m_balanceHintLabel);
    mainLayout->addWidget(buttons);

    connect(m_kindSlider, &KindSliderWidget::kindChanged,
            this, &TransactionDialog::populateCategoriesForKind);
    connect(m_kindSlider, &KindSliderWidget::kindChanged,
            this, &TransactionDialog::updateBalanceHint);
    connect(m_accountCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &TransactionDialog::updateBalanceHint);
    connect(m_amountSpin, qOverload<int>(&QSpinBox::valueChanged),
            this, &TransactionDialog::updateBalanceHint);
    connect(m_dateEdit, &RichDateEdit::dateChanged,
            this, &TransactionDialog::updateBalanceHint);

    // Auto-categorisation a la volee depuis les regles configurees
    if (m_initial.id == 0) {
        connect(m_descriptionEdit, &QLineEdit::textChanged, this, [this](const QString &txt) {
            const int matchedCat = m_context.settings().matchCategoryForDescription(txt);
            if (matchedCat > 0) {
                const int idx = m_categoryCombo->findData(matchedCat);
                if (idx >= 0) {
                    m_categoryCombo->setCurrentIndex(idx);
                }
            }
        });
    }

    populateCategoriesForKind();
    if (m_initial.categoryId > 0) {
        const int idx = m_categoryCombo->findData(m_initial.categoryId);
        if (idx >= 0) {
            m_categoryCombo->setCurrentIndex(idx);
        }
    }
    updateBalanceHint();
}

Transaction TransactionDialog::result() const
{
    Transaction tx = m_initial;
    tx.accountId = m_accountCombo->currentData().toInt();
    tx.categoryId = m_categoryCombo->currentData().toInt();
    tx.kind = m_kindSlider->kind();
    tx.amount = m_amountSpin->value();
    tx.date = m_dateEdit->date();
    tx.description = m_descriptionEdit->text().trimmed();

    tx.tagIds.clear();
    for (const QPushButton *chip : m_tagChips) {
        if (chip->isChecked()) {
            tx.tagIds.append(chip->property("tagId").toInt());
        }
    }
    return tx;
}

void TransactionDialog::populateCategoriesForKind()
{
    const int previousId = m_categoryCombo->currentData().toInt();
    const TransactionKind selectedKind = m_kindSlider->kind();

    m_categoryCombo->clear();
    for (const Category &cat : m_context.categories().findAll()) {
        const bool compatible =
            (cat.kind == CategoryKind::Both)
            || (selectedKind == TransactionKind::Income && cat.kind == CategoryKind::Income)
            || (selectedKind == TransactionKind::Expense && cat.kind == CategoryKind::Expense);
        if (compatible) {
            m_categoryCombo->addItem(cat.name, cat.id);
        }
    }

    const int idx = m_categoryCombo->findData(previousId);
    if (idx >= 0) {
        m_categoryCombo->setCurrentIndex(idx);
    }
}

void TransactionDialog::updateBalanceHint()
{
    if (m_balanceHintLabel == nullptr) {
        return;
    }
    const int accId = m_accountCombo->currentData().toInt();
    const qint64 amount = m_amountSpin->value();
    const bool isExpense = (m_kindSlider->kind() == TransactionKind::Expense);
    qint64 available = 0;
    const bool canDebit = m_context.accounts().canAfford(accId, amount, m_initial.id, &available);
    const bool ok = !isExpense || canDebit;

    if (!ok) {
        m_balanceHintLabel->setText(
            QStringLiteral("Attention : solde insuffisant (%1 disponible sur ce compte). Un compte ne peut pas descendre sous 0 XOF.")
                .arg(AppInfo::formatAmount(available)));
        m_balanceHintLabel->setStyleSheet(QStringLiteral("color: #DC2626; font-weight: 700;"));
        return;
    }

    const MonthlySummary ms = m_context.statistics().monthlySummary(m_dateEdit->date());
    const qint64 deltaExp = isExpense ? (amount - (m_initial.id > 0 && m_initial.kind == TransactionKind::Expense ? m_initial.amount : 0)) : 0;
    const qint64 deltaInc = !isExpense ? (amount - (m_initial.id > 0 && m_initial.kind == TransactionKind::Income ? m_initial.amount : 0)) : 0;
    if ((ms.expenses + deltaExp) > (ms.income + deltaInc) && isExpense && amount > 0) {
        m_balanceHintLabel->setText(
            QStringLiteral("Disponible : %1 | Avertissement : vos dépenses du mois dépasseront vos gains (baisse de la valeur nette).")
                .arg(AppInfo::formatAmount(available)));
        m_balanceHintLabel->setStyleSheet(QStringLiteral("color: #D97706; font-weight: 600;"));
    } else {
        m_balanceHintLabel->setText(QStringLiteral("Disponible sur ce compte : %1").arg(AppInfo::formatAmount(available)));
        m_balanceHintLabel->setStyleSheet(QStringLiteral("color: #6F7563; font-weight: 500;"));
    }
}

void TransactionDialog::onSaveClicked()
{
    const Transaction tx = result();
    if (tx.kind == TransactionKind::Expense) {
        qint64 available = 0;
        if (!m_context.accounts().canAfford(tx.accountId, tx.amount, m_initial.id, &available)) {
            QMessageBox::warning(
                this,
                QStringLiteral("Solde insuffisant"),
                QStringLiteral("Impossible d'enregistrer une dépense de %1 sur ce compte (disponible : %2).\n"
                               "Le solde d'un compte ne peut pas être négatif.")
                    .arg(AppInfo::formatAmount(tx.amount), AppInfo::formatAmount(available)));
            return;
        }
    }
    accept();
}

#include "TransactionDialog.moc"
