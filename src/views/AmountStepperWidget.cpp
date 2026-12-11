/**
 * @file AmountStepperWidget.cpp
 * @brief Implémentation du sélecteur de montant graphique sans flèches système.
 * @author Groupe 08
 */

#include "views/AmountStepperWidget.h"

#include "utils/AppInfo.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLatin1Char>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QVariant>

AmountStepperWidget::AmountStepperWidget(const QString &tag,
                                         qint64 step,
                                         bool unlimitedWhenNegative,
                                         QWidget *parent)
    : QFrame(parent)
    , m_tag(tag)
    , m_step(qMax<qint64>(1, step))
    , m_unlimitedWhenNegative(unlimitedWhenNegative)
    , m_min(unlimitedWhenNegative ? -1 : 0)
    , m_value(unlimitedWhenNegative ? -1 : 0)
{
    setObjectName(QStringLiteral("amountStepper"));
    setFixedHeight(34);

    auto *lay = new QHBoxLayout(this);
    lay->setContentsMargins(8, 2, 4, 2);
    lay->setSpacing(4);

    m_tagLabel = new QLabel(m_tag.toUpper(), this);
    m_tagLabel->setObjectName(QStringLiteral("stepperTag"));

    m_minusBtn = new QPushButton(QStringLiteral("-"), this);
    m_minusBtn->setProperty("stepperBtn", true);
    m_minusBtn->setFixedSize(24, 24);
    m_minusBtn->setCursor(Qt::PointingHandCursor);
    m_minusBtn->setToolTip(QStringLiteral("Diminuer (%1)").arg(AppInfo::formatAmount(m_step, m_suffix)));

    m_edit = new QLineEdit(this);
    m_edit->setObjectName(QStringLiteral("stepperEdit"));
    m_edit->setAlignment(Qt::AlignCenter);
    m_edit->setMinimumWidth(86);
    m_edit->setMaximumWidth(120);
    m_edit->setToolTip(QStringLiteral("Cliquez pour saisir directement un montant"));

    m_plusBtn = new QPushButton(QStringLiteral("+"), this);
    m_plusBtn->setProperty("stepperBtn", true);
    m_plusBtn->setFixedSize(24, 24);
    m_plusBtn->setCursor(Qt::PointingHandCursor);
    m_plusBtn->setToolTip(QStringLiteral("Augmenter (%1)").arg(AppInfo::formatAmount(m_step, m_suffix)));

    lay->addWidget(m_tagLabel);
    lay->addWidget(m_minusBtn);
    lay->addWidget(m_edit, 1);
    lay->addWidget(m_plusBtn);

    connect(m_minusBtn, &QPushButton::clicked, this, [this]() { stepBy(-m_step); });
    connect(m_plusBtn, &QPushButton::clicked, this, [this]() { stepBy(m_step); });
    connect(m_edit, &QLineEdit::editingFinished, this, &AmountStepperWidget::commitText);

    refreshDisplay();
}

qint64 AmountStepperWidget::value() const
{
    return m_value;
}

void AmountStepperWidget::setValue(qint64 value)
{
    const qint64 clamped = qBound(m_min, value, m_max);
    if (m_value == clamped) {
        refreshDisplay();
        return;
    }
    m_value = clamped;
    refreshDisplay();
    emit valueChanged(m_value);
}

void AmountStepperWidget::setRange(qint64 minVal, qint64 maxVal)
{
    m_min = minVal;
    m_max = qMax(minVal, maxVal);
    setValue(m_value);
}

void AmountStepperWidget::setCurrencySuffix(const QString &suffix)
{
    if (!suffix.trimmed().isEmpty()) {
        m_suffix = suffix.trimmed();
        refreshDisplay();
    }
}

void AmountStepperWidget::stepBy(qint64 delta)
{
    qint64 next = m_value;
    if (m_unlimitedWhenNegative && m_value < 0) {
        next = (delta > 0) ? m_step : -1;
    } else {
        next += delta;
        if (m_unlimitedWhenNegative && delta < 0 && next <= 0) {
            next = -1;
        }
    }
    setValue(next);
}

void AmountStepperWidget::commitText()
{
    const QString raw = m_edit->text().trimmed();
    if (raw.isEmpty() || raw.compare(QStringLiteral("Illimité"), Qt::CaseInsensitive) == 0) {
        setValue(m_unlimitedWhenNegative ? -1 : 0);
        return;
    }
    QString digits = raw;
    digits.remove(QRegularExpression(QStringLiteral("[^0-9]")));
    if (digits.isEmpty()) {
        refreshDisplay();
        return;
    }
    bool ok = false;
    const qint64 parsed = digits.toLongLong(&ok);
    if (ok) {
        setValue(parsed);
    } else {
        refreshDisplay();
    }
}

void AmountStepperWidget::refreshDisplay()
{
    m_edit->blockSignals(true);
    if (m_unlimitedWhenNegative && m_value < 0) {
        m_edit->setText(QStringLiteral("Illimité"));
    } else {
        m_edit->setText(AppInfo::formatAmount(m_value, m_suffix));
    }
    m_edit->blockSignals(false);
}
