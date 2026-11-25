/**
 * @file VideoPipOverlay.cpp
 * @brief Implémentation du lecteur vidéo flottant Picture-in-Picture en coin d'écran.
 * @author Groupe 08
 */

#include "views/VideoPipOverlay.h"

#include "views/UiIcons.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QVBoxLayout>
#include <QVariant>
#include <QVideoWidget>

VideoPipOverlay::VideoPipOverlay(QWidget *parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("videoPip"));
    setFrameShape(QFrame::NoFrame);
    setFixedSize(360, 232);
    setVisible(false);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(1, 1, 1, 1);
    layout->setSpacing(0);

    // Barre supérieure compacte déplaçable à la souris
    m_headerBar = new QFrame(this);
    m_headerBar->setObjectName(QStringLiteral("videoPipHeader"));
    m_headerBar->setFixedHeight(32);
    m_headerBar->setCursor(Qt::SizeAllCursor);
    m_headerBar->installEventFilter(this);

    auto *headLay = new QHBoxLayout(m_headerBar);
    headLay->setContentsMargins(10, 2, 6, 2);
    headLay->setSpacing(4);

    m_titleLabel = new QLabel(QStringLiteral("Lecteur vidéo PiP"), m_headerBar);
    m_titleLabel->setObjectName(QStringLiteral("videoPipTitle"));
    m_titleLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);

    m_cornerBtn = new QPushButton(QStringLiteral("↘"), m_headerBar);
    m_cornerBtn->setProperty("mediaIcon", true);
    m_cornerBtn->setFixedSize(24, 24);
    m_cornerBtn->setCursor(Qt::PointingHandCursor);
    m_cornerBtn->setToolTip(QStringLiteral("Changer de coin d'ancrage"));

    m_sizeBtn = new QPushButton(m_headerBar);
    m_sizeBtn->setProperty("mediaIcon", true);
    m_sizeBtn->setFixedSize(24, 24);
    m_sizeBtn->setIconSize(QSize(13, 13));
    m_sizeBtn->setCursor(Qt::PointingHandCursor);
    m_sizeBtn->setToolTip(QStringLiteral("Agrandir / réduire la fenêtre vidéo"));

    m_closeBtn = new QPushButton(m_headerBar);
    m_closeBtn->setProperty("mediaIcon", true);
    m_closeBtn->setFixedSize(24, 24);
    m_closeBtn->setIconSize(QSize(13, 13));
    m_closeBtn->setCursor(Qt::PointingHandCursor);
    m_closeBtn->setToolTip(QStringLiteral("Fermer l'aperçu vidéo"));

    headLay->addWidget(m_titleLabel, 1);
    headLay->addWidget(m_cornerBtn);
    headLay->addWidget(m_sizeBtn);
    headLay->addWidget(m_closeBtn);

    m_videoWidget = new QVideoWidget(this);
    m_videoWidget->setStyleSheet(QStringLiteral("background-color: #020617;"));

    layout->addWidget(m_headerBar);
    layout->addWidget(m_videoWidget, 1);

    connect(m_cornerBtn, &QPushButton::clicked, this, &VideoPipOverlay::cycleCorner);
    connect(m_sizeBtn, &QPushButton::clicked, this, &VideoPipOverlay::toggleSize);
    connect(m_closeBtn, &QPushButton::clicked, this, [this]() {
        setVisible(false);
        emit closedByUser();
    });

    setDarkTheme(false);
}

QVideoWidget *VideoPipOverlay::videoWidget() const
{
    return m_videoWidget;
}

void VideoPipOverlay::setTitle(const QString &title)
{
    m_titleLabel->setText(title.isEmpty() ? QStringLiteral("Vidéo en cours") : title);
}

void VideoPipOverlay::setDarkTheme(bool dark)
{
    m_dark = dark;
    const QColor fg = dark ? QColor(QStringLiteral("#E2E8F0")) : QColor(QStringLiteral("#18181B"));
    m_sizeBtn->setIcon(UiIcons::icon(UiIcons::Kind::Expand, fg, 13));
    m_closeBtn->setIcon(UiIcons::icon(UiIcons::Kind::Close, fg, 13));
}

void VideoPipOverlay::setBottomReservedHeight(int px)
{
    m_bottomReserved = px;
    if (!m_customMoved) {
        repositionInParent();
    }
}

void VideoPipOverlay::repositionInParent()
{
    QWidget *p = parentWidget();
    if (p == nullptr) {
        return;
    }

    const int marginX = 16;
    const int topY = 72; // Sous #topBar
    const int bottomRightReserve = 82; // Laisse le bouton rond flottant accessible
    const int pw = p->width();
    const int ph = p->height();

    int x = marginX;
    int y = topY;

    switch (m_corner) {
    case Corner::BottomRight:
        x = qMax(marginX, pw - width() - bottomRightReserve);
        y = qMax(topY, ph - height() - m_bottomReserved);
        break;
    case Corner::TopRight:
        x = qMax(marginX, pw - width() - marginX);
        y = topY;
        break;
    case Corner::BottomLeft:
        x = marginX;
        y = qMax(topY, ph - height() - m_bottomReserved);
        break;
    case Corner::TopLeft:
        x = marginX;
        y = topY;
        break;
    }

    move(x, y);
    raise();
}

void VideoPipOverlay::cycleCorner()
{
    m_customMoved = false;
    m_corner = static_cast<Corner>((static_cast<int>(m_corner) + 1) % 4);
    static const char *kArrows[] = {"↘", "↗", "↙", "↖"};
    m_cornerBtn->setText(QString::fromUtf8(kArrows[static_cast<int>(m_corner)]));
    repositionInParent();
}

void VideoPipOverlay::toggleSize()
{
    m_large = !m_large;
    setFixedSize(m_large ? QSize(520, 324) : QSize(360, 232));
    if (!m_customMoved) {
        repositionInParent();
    } else if (QWidget *p = parentWidget()) {
        move(qBound(8, x(), qMax(8, p->width() - width() - 8)),
             qBound(64, y(), qMax(64, p->height() - height() - m_bottomReserved)));
    }
}

bool VideoPipOverlay::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_headerBar) {
        if (event->type() == QEvent::MouseButtonPress) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me->button() == Qt::LeftButton) {
                m_dragging = true;
                m_dragOffset = me->globalPos() - pos();
                return true;
            }
        } else if (event->type() == QEvent::MouseMove && m_dragging) {
            auto *me = static_cast<QMouseEvent *>(event);
            QPoint next = me->globalPos() - m_dragOffset;
            if (QWidget *p = parentWidget()) {
                next.setX(qBound(8, next.x(), qMax(8, p->width() - width() - 8)));
                next.setY(qBound(64, next.y(), qMax(64, p->height() - height() - 78)));
            }
            m_customMoved = true;
            move(next);
            return true;
        } else if (event->type() == QEvent::MouseButtonRelease && m_dragging) {
            m_dragging = false;
            return true;
        }
    }
    return QFrame::eventFilter(watched, event);
}
