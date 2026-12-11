/**
 * @file VideoPipOverlay.h
 * @brief Fenetre video Picture-in-Picture detachable hors de la fenetre principale.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_VIDEOPIPOVERLAY_H
#define CASHFLOOD_VIEWS_VIDEOPIPOVERLAY_H

#include <QFrame>
#include <QImage>
#include <QPoint>
#include <QPointer>

class QLabel;
class QProgressBar;
class QPushButton;
class QStackedWidget;
class QVideoWidget;

/**
 * @brief Lecteur video flottant ancrable ou detachable en fenetre libre sur tout l'ecran.
 */
class VideoPipOverlay : public QFrame
{
    Q_OBJECT

public:
    enum class Corner
    {
        BottomRight = 0,
        TopRight = 1,
        BottomLeft = 2,
        TopLeft = 3
    };

    explicit VideoPipOverlay(QWidget *hostWindow = nullptr);

    QVideoWidget *videoWidget() const;
    void setFrame(const QImage &frame);
    void clearFrame();
    void showNativeVideoSurface();
    void setTitle(const QString &title);
    void setPlayingState(bool playing);
    void setProgress(qint64 posMs, qint64 durMs);
    void setDarkTheme(bool dark);
    void setBottomReservedHeight(int px);
    void setDetached(bool detached);
    bool isDetached() const;
    void repositionInParent();

signals:
    void closedByUser();
    void rewindRequested();
    void playPauseRequested();
    void forwardRequested();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void cycleCorner();
    void toggleSize();
    void toggleDetached();

private:
    class FrameSurface;

    QPointer<QWidget> m_hostWindow;
    QFrame *m_headerBar = nullptr;
    QLabel *m_titleLabel = nullptr;
    QLabel *m_timeLabel = nullptr;
    QProgressBar *m_progressBar = nullptr;
    QPushButton *m_detachBtn = nullptr;
    QPushButton *m_cornerBtn = nullptr;
    QPushButton *m_sizeBtn = nullptr;
    QPushButton *m_closeBtn = nullptr;
    QPushButton *m_rewindBtn = nullptr;
    QPushButton *m_playBtn = nullptr;
    QPushButton *m_forwardBtn = nullptr;

    QStackedWidget *m_surfaceStack = nullptr;
    FrameSurface *m_frameSurface = nullptr;
    QVideoWidget *m_videoWidget = nullptr;

    Corner m_corner = Corner::BottomRight;
    bool m_large = false;
    bool m_detached = false;
    bool m_customMoved = false;
    bool m_dragging = false;
    bool m_dark = false;
    bool m_playing = false;
    int m_bottomReserved = 88;
    QPoint m_dragOffset;
};

#endif // CASHFLOOD_VIEWS_VIDEOPIPOVERLAY_H
