/**
 * @file VideoPipOverlay.cpp
 * @brief Implementation du lecteur video flottant detachable hors fenetre.
 * @author Groupe 08
 */

#include "views/VideoPipOverlay.h"

#include "utils/AppInfo.h"
#include "views/UiIcons.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QProgressBar>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QVariant>
#include <QVideoWidget>

class VideoPipOverlay::FrameSurface : public QWidget
{
public:
    explicit FrameSurface(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setAttribute(Qt::WA_OpaquePaintEvent, true);
    }

    void setImage(const QImage &img)
    {
        m_frame = img;
        update();
    }

    void clear()
    {
        m_frame = QImage();
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event)
        QPainter p(this);
        p.fillRect(rect(), QColor(QStringLiteral("#020617")));
        if (m_frame.isNull()) {
            return;
        }
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        const QSize target = m_frame.size().scaled(size(), Qt::KeepAspectRatio);
        const QRect dst((width() - target.width()) / 2,
                        (height() - target.height()) / 2,
                        target.width(),
                        target.height());
        p.drawImage(dst, m_frame);
    }

private:
    QImage m_frame;
};

VideoPipOverlay::VideoPipOverlay(QWidget *hostWindow)
    : QFrame(hostWindow)
    , m_hostWindow(hostWindow)
{
    setObjectName(QStringLiteral("videoPip"));
    setWindowIcon(AppInfo::appIcon());
    setFrameShape(QFrame::NoFrame);
    setFixedSize(372, 260);
    setVisible(false);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(1, 1, 1, 1);
    layout->setSpacing(0);

    m_headerBar = new QFrame(this);
    m_headerBar->setObjectName(QStringLiteral("videoPipHeader"));
    m_headerBar->setFixedHeight(32);
    m_headerBar->setCursor(Qt::SizeAllCursor);
    m_headerBar->installEventFilter(this);

    auto *headLay = new QHBoxLayout(m_headerBar);
    headLay->setContentsMargins(10, 2, 6, 2);
    headLay->setSpacing(4);

    m_titleLabel = new QLabel(QStringLiteral("Video"), m_headerBar);
    m_titleLabel->setObjectName(QStringLiteral("videoPipTitle"));
    m_titleLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);

    m_detachBtn = new QPushButton(QStringLiteral("Sortir"), m_headerBar);
    m_detachBtn->setProperty("pipChip", true);
    m_detachBtn->setFixedHeight(23);
    m_detachBtn->setCursor(Qt::PointingHandCursor);
    m_detachBtn->setToolTip(QStringLiteral("Detacher la fenetre video pour la deplacer librement sur tout l'ecran"));

    m_cornerBtn = new QPushButton(QStringLiteral("Coin"), m_headerBar);
    m_cornerBtn->setProperty("pipChip", true);
    m_cornerBtn->setFixedHeight(23);
    m_cornerBtn->setCursor(Qt::PointingHandCursor);
    m_cornerBtn->setToolTip(QStringLiteral("Changer de coin dans la fenetre"));

    m_sizeBtn = new QPushButton(m_headerBar);
    m_sizeBtn->setProperty("pipChip", true);
    m_sizeBtn->setFixedSize(24, 24);
    m_sizeBtn->setIconSize(QSize(13, 13));
    m_sizeBtn->setCursor(Qt::PointingHandCursor);
    m_sizeBtn->setToolTip(QStringLiteral("Agrandir ou reduire la fenetre video"));

    m_closeBtn = new QPushButton(m_headerBar);
    m_closeBtn->setProperty("pipChip", true);
    m_closeBtn->setFixedSize(24, 24);
    m_closeBtn->setIconSize(QSize(13, 13));
    m_closeBtn->setCursor(Qt::PointingHandCursor);
    m_closeBtn->setToolTip(QStringLiteral("Fermer la video"));

    headLay->addWidget(m_titleLabel, 1);
    headLay->addWidget(m_detachBtn);
    headLay->addWidget(m_cornerBtn);
    headLay->addWidget(m_sizeBtn);
    headLay->addWidget(m_closeBtn);

    m_surfaceStack = new QStackedWidget(this);
    m_frameSurface = new FrameSurface(m_surfaceStack);
    m_videoWidget = new QVideoWidget(m_surfaceStack);
    m_videoWidget->setStyleSheet(QStringLiteral("background-color: #020617;"));
    m_surfaceStack->addWidget(m_frameSurface);
    m_surfaceStack->addWidget(m_videoWidget);

    m_progressBar = new QProgressBar(this);
    m_progressBar->setObjectName(QStringLiteral("videoPipProgress"));
    m_progressBar->setTextVisible(false);
    m_progressBar->setFixedHeight(4);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);

    auto *miniBar = new QFrame(this);
    miniBar->setObjectName(QStringLiteral("videoPipFooter"));
    miniBar->setFixedHeight(36);
    auto *miniLay = new QHBoxLayout(miniBar);
    miniLay->setContentsMargins(10, 4, 10, 4);
    miniLay->setSpacing(8);

    m_timeLabel = new QLabel(QStringLiteral("00:00 / 00:00"), miniBar);
    m_timeLabel->setObjectName(QStringLiteral("videoPipTime"));

    m_rewindBtn = new QPushButton(QStringLiteral("-10s"), miniBar);
    m_rewindBtn->setProperty("pipChip", true);
    m_rewindBtn->setFixedHeight(24);
    m_rewindBtn->setCursor(Qt::PointingHandCursor);
    m_rewindBtn->setToolTip(QStringLiteral("Reculer de 10 secondes"));

    m_playBtn = new QPushButton(miniBar);
    m_playBtn->setObjectName(QStringLiteral("videoPipPlayBtn"));
    m_playBtn->setFixedSize(28, 28);
    m_playBtn->setIconSize(QSize(13, 13));
    m_playBtn->setCursor(Qt::PointingHandCursor);
    m_playBtn->setToolTip(QStringLiteral("Lecture / Pause"));

    m_forwardBtn = new QPushButton(QStringLiteral("+10s"), miniBar);
    m_forwardBtn->setProperty("pipChip", true);
    m_forwardBtn->setFixedHeight(24);
    m_forwardBtn->setCursor(Qt::PointingHandCursor);
    m_forwardBtn->setToolTip(QStringLiteral("Avancer de 10 secondes"));

    miniLay->addWidget(m_timeLabel);
    miniLay->addStretch();
    miniLay->addWidget(m_rewindBtn);
    miniLay->addWidget(m_playBtn);
    miniLay->addWidget(m_forwardBtn);

    layout->addWidget(m_headerBar);
    layout->addWidget(m_surfaceStack, 1);
    layout->addWidget(m_progressBar);
    layout->addWidget(miniBar);

    connect(m_detachBtn, &QPushButton::clicked, this, &VideoPipOverlay::toggleDetached);
    connect(m_cornerBtn, &QPushButton::clicked, this, &VideoPipOverlay::cycleCorner);
    connect(m_sizeBtn, &QPushButton::clicked, this, &VideoPipOverlay::toggleSize);
    connect(m_closeBtn, &QPushButton::clicked, this, [this]() {
        setVisible(false);
        emit closedByUser();
    });
    connect(m_rewindBtn, &QPushButton::clicked, this, &VideoPipOverlay::rewindRequested);
    connect(m_playBtn, &QPushButton::clicked, this, &VideoPipOverlay::playPauseRequested);
    connect(m_forwardBtn, &QPushButton::clicked, this, &VideoPipOverlay::forwardRequested);

    setDarkTheme(false);
}

QVideoWidget *VideoPipOverlay::videoWidget() const
{
    return m_videoWidget;
}

void VideoPipOverlay::setFrame(const QImage &frame)
{
    m_surfaceStack->setCurrentIndex(0);
    m_frameSurface->setImage(frame);
}

void VideoPipOverlay::clearFrame()
{
    m_frameSurface->clear();
}

void VideoPipOverlay::showNativeVideoSurface()
{
    m_surfaceStack->setCurrentIndex(1);
}

void VideoPipOverlay::setTitle(const QString &title)
{
    m_titleLabel->setText(title.isEmpty() ? QStringLiteral("Video en cours") : title);
}

void VideoPipOverlay::setPlayingState(bool playing)
{
    m_playing = playing;
    setDarkTheme(m_dark);
}

void VideoPipOverlay::setProgress(qint64 posMs, qint64 durMs)
{
    auto fmt = [](qint64 ms) {
        const qint64 secs = qMax<qint64>(0, ms) / 1000;
        return QStringLiteral("%1:%2")
            .arg(secs / 60, 2, 10, QLatin1Char('0'))
            .arg(secs % 60, 2, 10, QLatin1Char('0'));
    };
    if (m_progressBar != nullptr) {
        if (durMs > 0) {
            m_progressBar->setRange(0, static_cast<int>(durMs));
            m_progressBar->setValue(static_cast<int>(qBound<qint64>(0, posMs, durMs)));
        } else {
            m_progressBar->setRange(0, 100);
            m_progressBar->setValue(0);
        }
    }
    if (m_timeLabel != nullptr) {
        m_timeLabel->setText(durMs > 0
                                 ? QStringLiteral("%1 / %2").arg(fmt(posMs), fmt(durMs))
                                 : fmt(posMs));
    }
}

void VideoPipOverlay::setDarkTheme(bool dark)
{
    m_dark = dark;
    // La barre PiP reste sombre en verre fume dans les deux themes : icones claires haute lisibilite
    const QColor fg(QStringLiteral("#F3F5EE"));
    const QColor playFg(QStringLiteral("#11130C"));
    m_sizeBtn->setIcon(UiIcons::icon(UiIcons::Kind::Expand, fg, 13));
    m_closeBtn->setIcon(UiIcons::icon(UiIcons::Kind::Close, fg, 13));
    m_playBtn->setIcon(UiIcons::icon(m_playing ? UiIcons::Kind::Pause : UiIcons::Kind::Play, playFg, 12));
}

void VideoPipOverlay::setBottomReservedHeight(int px)
{
    m_bottomReserved = px;
    if (!m_detached && !m_customMoved) {
        repositionInParent();
    }
}

void VideoPipOverlay::setDetached(bool detached)
{
    if (m_detached == detached) {
        return;
    }
    const bool wasVisible = isVisible();
    const QPoint globalTopLeft = mapToGlobal(QPoint(0, 0));

    m_detached = detached;
    if (m_detached) {
        setParent(nullptr);
        setWindowFlags(Qt::Window | Qt::WindowStaysOnTopHint | Qt::FramelessWindowHint);
        m_detachBtn->setText(QStringLiteral("Ancrer"));
        m_detachBtn->setToolTip(QStringLiteral("Replacer la video dans la fenetre Ca$hfl00d"));
        m_cornerBtn->setVisible(false);
        move(globalTopLeft + QPoint(24, 24));
        if (wasVisible) {
            show();
            raise();
        }
    } else {
        setWindowFlags(Qt::Widget);
        if (m_hostWindow != nullptr) {
            setParent(m_hostWindow);
        }
        m_detachBtn->setText(QStringLiteral("Sortir"));
        m_detachBtn->setToolTip(QStringLiteral("Detacher la fenetre video pour la deplacer librement sur tout l'ecran"));
        m_cornerBtn->setVisible(true);
        m_customMoved = false;
        if (wasVisible) {
            show();
            repositionInParent();
        }
    }
}

bool VideoPipOverlay::isDetached() const
{
    return m_detached;
}

void VideoPipOverlay::toggleDetached()
{
    setDetached(!m_detached);
}

void VideoPipOverlay::repositionInParent()
{
    if (m_detached) {
        if (isVisible()) {
            raise();
        }
        return;
    }
    QWidget *p = parentWidget();
    if (p == nullptr) {
        return;
    }

    const int marginX = 16;
    const int topY = 82;
    const int pw = p->width();
    const int ph = p->height();

    int x = marginX;
    int y = topY;

    switch (m_corner) {
    case Corner::BottomRight:
        x = qMax(marginX, pw - width() - marginX);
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
    repositionInParent();
}

void VideoPipOverlay::toggleSize()
{
    m_large = !m_large;
    setFixedSize(m_large ? QSize(560, 368) : QSize(372, 260));
    if (!m_detached && !m_customMoved) {
        repositionInParent();
    }
}

bool VideoPipOverlay::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_headerBar) {
        if (event->type() == QEvent::MouseButtonPress) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me->button() == Qt::LeftButton) {
                m_dragging = true;
                m_dragOffset = m_detached ? (me->globalPos() - frameGeometry().topLeft())
                                          : (me->globalPos() - pos());
                return true;
            }
        } else if (event->type() == QEvent::MouseMove && m_dragging) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (m_detached) {
                move(me->globalPos() - m_dragOffset);
                return true;
            }
            QPoint next = me->globalPos() - m_dragOffset;
            if (QWidget *p = parentWidget()) {
                // Si l'utilisateur glisse hors des limites de Ca$hfl00d, la fenetre sort librement sur le bureau
                if (next.x() < -20 || next.y() < 0 || next.x() + width() > p->width() + 20 || next.y() + height() > p->height() + 20) {
                    setDetached(true);
                    m_dragOffset = me->globalPos() - frameGeometry().topLeft();
                    return true;
                }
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
