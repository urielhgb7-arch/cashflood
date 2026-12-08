/**
 * @file RichDateEdit.cpp
 * @brief Implémentation du calendrier popup Année / Mois / Semaine / Jour.
 * @author Groupe 08
 */

#include "views/RichDateEdit.h"

#include "views/UiIcons.h"

#include <QApplication>
#include <QDesktopWidget>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

/**
 * @brief Fenêtre popup du calendrier Année / Mois / Semaine ISO / Jour.
 */
class CalendarPopup : public QFrame
{
public:
    CalendarPopup(const QDate &initial,
                  std::function<void(const QDate &)> onPickDate,
                  std::function<void(const QDate &, const QDate &)> onPickWeek,
                  QWidget *parent = nullptr)
        : QFrame(parent, Qt::Popup | Qt::FramelessWindowHint)
        , m_selected(initial.isValid() ? initial : QDate::currentDate())
        , m_viewYear(m_selected.year())
        , m_viewMonth(m_selected.month())
        , m_onPickDate(std::move(onPickDate))
        , m_onPickWeek(std::move(onPickWeek))
    {
        setObjectName(QStringLiteral("richCalendarPopup"));
        setProperty("card", true);
        setFixedWidth(366);

        auto *root = new QVBoxLayout(this);
        root->setContentsMargins(12, 12, 12, 12);
        root->setSpacing(10);

        // 1. Barre Annee + Semaine directe
        auto *topBar = new QHBoxLayout();
        topBar->setSpacing(6);

        auto *prevYear = new QPushButton(QStringLiteral("<"), this);
        prevYear->setFixedSize(28, 28);
        m_yearLabel = new QLabel(this);
        m_yearLabel->setProperty("sectionTitle", true);
        m_yearLabel->setAlignment(Qt::AlignCenter);
        auto *nextYear = new QPushButton(QStringLiteral(">"), this);
        nextYear->setFixedSize(28, 28);

        auto *prevWeek = new QPushButton(QStringLiteral("<"), this);
        prevWeek->setFixedSize(28, 28);
        m_weekLabel = new QLabel(this);
        m_weekLabel->setProperty("mono", true);
        m_weekLabel->setAlignment(Qt::AlignCenter);
        auto *nextWeek = new QPushButton(QStringLiteral(">"), this);
        nextWeek->setFixedSize(28, 28);

        topBar->addWidget(prevYear);
        topBar->addWidget(m_yearLabel);
        topBar->addWidget(nextYear);
        topBar->addStretch(1);
        topBar->addWidget(prevWeek);
        topBar->addWidget(m_weekLabel);
        topBar->addWidget(nextWeek);
        root->addLayout(topBar);

        // 2. Grille 12 Mois en 1 clic
        auto *monthsGrid = new QGridLayout();
        monthsGrid->setSpacing(4);
        const QStringList monthNames = {
            QStringLiteral("Jan"), QStringLiteral("Fév"), QStringLiteral("Mar"), QStringLiteral("Avr"),
            QStringLiteral("Mai"), QStringLiteral("Juin"), QStringLiteral("Juil"), QStringLiteral("Août"),
            QStringLiteral("Sep"), QStringLiteral("Oct"), QStringLiteral("Nov"), QStringLiteral("Déc")
        };
        for (int m = 0; m < 12; ++m) {
            auto *btn = new QPushButton(monthNames.at(m), this);
            btn->setProperty("segment", true);
            btn->setCheckable(true);
            btn->setFixedHeight(28);
            btn->setCursor(Qt::PointingHandCursor);
            connect(btn, &QPushButton::clicked, this, [this, m]() {
                m_viewMonth = m + 1;
                const int maxD = QDate(m_viewYear, m_viewMonth, 1).daysInMonth();
                m_selected = QDate(m_viewYear, m_viewMonth, qMin(m_selected.day(), maxD));
                rebuildGrid();
            });
            m_monthBtns.append(btn);
            monthsGrid->addWidget(btn, m / 6, m % 6);
        }
        root->addLayout(monthsGrid);

        // 3. Grille Semaines (Sxx) + Jours (Lun..Dim)
        m_daysGrid = new QGridLayout();
        m_daysGrid->setSpacing(4);
        root->addLayout(m_daysGrid);

        // 4. Raccourcis rapides
        auto *presets = new QHBoxLayout();
        presets->setSpacing(6);
        auto *todayBtn = new QPushButton(QStringLiteral("Aujourd'hui"), this);
        auto *firstBtn = new QPushButton(QStringLiteral("1er mois"), this);
        auto *lastBtn = new QPushButton(QStringLiteral("Fin mois"), this);
        todayBtn->setProperty("segment", true);
        firstBtn->setProperty("segment", true);
        lastBtn->setProperty("segment", true);
        connect(todayBtn, &QPushButton::clicked, this, [this]() { pickAndClose(QDate::currentDate()); });
        connect(firstBtn, &QPushButton::clicked, this, [this]() { pickAndClose(QDate(m_viewYear, m_viewMonth, 1)); });
        connect(lastBtn, &QPushButton::clicked, this, [this]() {
            const QDate base(m_viewYear, m_viewMonth, 1);
            pickAndClose(QDate(m_viewYear, m_viewMonth, base.daysInMonth()));
        });
        presets->addWidget(todayBtn);
        presets->addWidget(firstBtn);
        presets->addWidget(lastBtn);
        root->addLayout(presets);

        connect(prevYear, &QPushButton::clicked, this, [this]() {
            --m_viewYear;
            const int maxD = QDate(m_viewYear, m_viewMonth, 1).daysInMonth();
            m_selected = QDate(m_viewYear, m_viewMonth, qMin(m_selected.day(), maxD));
            rebuildGrid();
        });
        connect(nextYear, &QPushButton::clicked, this, [this]() {
            ++m_viewYear;
            const int maxD = QDate(m_viewYear, m_viewMonth, 1).daysInMonth();
            m_selected = QDate(m_viewYear, m_viewMonth, qMin(m_selected.day(), maxD));
            rebuildGrid();
        });
        connect(prevWeek, &QPushButton::clicked, this, [this]() {
            m_selected = m_selected.addDays(-7);
            m_viewYear = m_selected.year();
            m_viewMonth = m_selected.month();
            rebuildGrid();
        });
        connect(nextWeek, &QPushButton::clicked, this, [this]() {
            m_selected = m_selected.addDays(7);
            m_viewYear = m_selected.year();
            m_viewMonth = m_selected.month();
            rebuildGrid();
        });

        rebuildGrid();
    }

private:
    void pickAndClose(const QDate &d)
    {
        if (m_onPickDate) {
            m_onPickDate(d);
        }
        close();
    }

    void rebuildGrid()
    {
        m_yearLabel->setText(QString::number(m_viewYear));
        int weekYear = 0;
        const int activeWk = m_selected.weekNumber(&weekYear);
        m_weekLabel->setText(QStringLiteral("Sem. S%1").arg(activeWk, 2, 10, QLatin1Char('0')));

        for (int i = 0; i < m_monthBtns.size(); ++i) {
            m_monthBtns.at(i)->setChecked(i + 1 == m_viewMonth);
        }

        while (QLayoutItem *item = m_daysGrid->takeAt(0)) {
            if (QWidget *w = item->widget()) {
                w->deleteLater();
            }
            delete item;
        }

        const QStringList headers = {
            QStringLiteral("Sem"), QStringLiteral("L"), QStringLiteral("M"),
            QStringLiteral("M"), QStringLiteral("J"), QStringLiteral("V"),
            QStringLiteral("S"), QStringLiteral("D")
        };
        for (int c = 0; c < headers.size(); ++c) {
            auto *hd = new QLabel(headers.at(c), this);
            hd->setProperty("muted", true);
            hd->setAlignment(Qt::AlignCenter);
            m_daysGrid->addWidget(hd, 0, c);
        }

        const QDate firstOfMonth(m_viewYear, m_viewMonth, 1);
        const int startOffset = firstOfMonth.dayOfWeek() - 1; // 0 = Lundi .. 6 = Dimanche
        const QDate gridStart = firstOfMonth.addDays(-startOffset);

        for (int row = 0; row < 6; ++row) {
            const QDate rowMonday = gridStart.addDays(row * 7);
            const int rowWeek = rowMonday.weekNumber();
            auto *wkBtn = new QPushButton(QStringLiteral("S%1").arg(rowWeek, 2, 10, QLatin1Char('0')), this);
            wkBtn->setFixedSize(40, 30);
            wkBtn->setProperty("segment", true);
            wkBtn->setCheckable(true);
            wkBtn->setChecked(rowWeek == activeWk);
            wkBtn->setToolTip(QStringLiteral("Sélectionner la semaine S%1 (%2 - %3)")
                                  .arg(rowWeek, 2, 10, QLatin1Char('0'))
                                  .arg(rowMonday.toString(QStringLiteral("dd/MM")),
                                       rowMonday.addDays(6).toString(QStringLiteral("dd/MM"))));
            connect(wkBtn, &QPushButton::clicked, this, [this, rowMonday]() {
                if (m_onPickWeek) {
                    m_onPickWeek(rowMonday, rowMonday.addDays(6));
                }
                pickAndClose(rowMonday);
            });
            m_daysGrid->addWidget(wkBtn, row + 1, 0);

            for (int col = 0; col < 7; ++col) {
                const QDate cellDate = rowMonday.addDays(col);
                auto *dayBtn = new QPushButton(QString::number(cellDate.day()), this);
                dayBtn->setFixedSize(36, 30);
                dayBtn->setCursor(Qt::PointingHandCursor);
                const bool inMonth = (cellDate.month() == m_viewMonth);
                const bool isSelected = (cellDate == m_selected);

                if (isSelected) {
                    dayBtn->setProperty("primary", true);
                } else if (!inMonth) {
                    dayBtn->setStyleSheet(QStringLiteral("opacity: 0.45; border-color: transparent; background: transparent;"));
                } else {
                    dayBtn->setStyleSheet(QStringLiteral("border-color: transparent; background: transparent;"));
                }

                connect(dayBtn, &QPushButton::clicked, this, [this, cellDate]() {
                    pickAndClose(cellDate);
                });
                m_daysGrid->addWidget(dayBtn, row + 1, col + 1);
            }
        }
    }

    QDate m_selected;
    int m_viewYear = 2026;
    int m_viewMonth = 1;
    std::function<void(const QDate &)> m_onPickDate;
    std::function<void(const QDate &, const QDate &)> m_onPickWeek;
    QLabel *m_yearLabel = nullptr;
    QLabel *m_weekLabel = nullptr;
    QList<QPushButton *> m_monthBtns;
    QGridLayout *m_daysGrid = nullptr;
};

} // namespace

RichDateEdit::RichDateEdit(const QDate &initialDate, QWidget *parent)
    : QWidget(parent)
    , m_date(initialDate.isValid() ? initialDate : QDate::currentDate())
{
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_triggerBtn = new QPushButton(this);
    m_triggerBtn->setCursor(Qt::PointingHandCursor);
    m_triggerBtn->setIcon(UiIcons::icon(UiIcons::Kind::Calendar, QColor(QStringLiteral("#6F7563")), 15));
    m_triggerBtn->setStyleSheet(QStringLiteral("text-align: left; padding: 6px 10px;"));
    connect(m_triggerBtn, &QPushButton::clicked, this, &RichDateEdit::openPopup);

    layout->addWidget(m_triggerBtn);
    refreshButtonText();
}

QDate RichDateEdit::date() const
{
    return m_date;
}

void RichDateEdit::setDate(const QDate &date)
{
    const QDate clean = date.isValid() ? date : QDate::currentDate();
    if (clean == m_date) {
        return;
    }
    m_date = clean;
    refreshButtonText();
    emit dateChanged(m_date);
}

void RichDateEdit::setDisplayFormat(const QString &format)
{
    if (!format.trimmed().isEmpty()) {
        m_format = format.trimmed();
        refreshButtonText();
    }
}

QString RichDateEdit::displayFormat() const
{
    return m_format;
}

void RichDateEdit::refreshButtonText()
{
    const int wk = m_date.weekNumber();
    if (m_format == QStringLiteral("MM/yyyy")) {
        m_triggerBtn->setText(m_date.toString(QStringLiteral("MM/yyyy")));
    } else {
        m_triggerBtn->setText(QStringLiteral("%1  (S%2)")
                                  .arg(m_date.toString(m_format))
                                  .arg(wk, 2, 10, QLatin1Char('0')));
    }
    const QLocale fr(QLocale::French);
    m_triggerBtn->setToolTip(QStringLiteral("%1 - Semaine S%2 (Année %3)\nCliquez pour ouvrir le calendrier complet")
                                 .arg(fr.toString(m_date, QStringLiteral("dddd dd MMMM yyyy")))
                                 .arg(wk, 2, 10, QLatin1Char('0'))
                                 .arg(m_date.year()));
}

void RichDateEdit::openPopup()
{
    auto *popup = new CalendarPopup(
        m_date,
        [this](const QDate &picked) { setDate(picked); },
        [this](const QDate &mon, const QDate &sun) { emit weekRangeSelected(mon, sun); },
        this);
    popup->setAttribute(Qt::WA_DeleteOnClose, true);

    const QPoint below = mapToGlobal(QPoint(0, height() + 4));
    const QRect screen = QApplication::desktop()->availableGeometry(this);
    int px = qBound(screen.left() + 8, below.x(), screen.right() - popup->width() - 8);
    int py = below.y();
    if (py + 340 > screen.bottom()) {
        py = mapToGlobal(QPoint(0, -340)).y();
    }
    popup->move(px, qMax(screen.top() + 8, py));
    popup->show();
}
