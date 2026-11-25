/**
 * @file VideoPipOverlay.h
 * @brief Fenêtre Picture-in-Picture (PiP) ancrable dans un coin de l'application pour vidéos locales/URL.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_VIDEOPIPOVERLAY_H
#define CASHFLOOD_VIEWS_VIDEOPIPOVERLAY_H

#include <QFrame>
#include <QPoint>

class QLabel;
class QPushButton;
class QVideoWidget;

/**
 * @brief Lecteur vidéo flottant en coin d'écran (Picture-in-Picture) permettant de suivre
 *        une vidéo téléchargée (YouTube, analyse boursière, cours) tout en travaillant.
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

    explicit VideoPipOverlay(QWidget *parent = nullptr);

    QVideoWidget *videoWidget() const;
    void setTitle(const QString &title);
    void setDarkTheme(bool dark);
    void setBottomReservedHeight(int px);
    void repositionInParent();

signals:
    void closedByUser();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void cycleCorner();
    void toggleSize();

private:
    QFrame *m_headerBar = nullptr;
    QLabel *m_titleLabel = nullptr;
    QPushButton *m_cornerBtn = nullptr;
    QPushButton *m_sizeBtn = nullptr;
    QPushButton *m_closeBtn = nullptr;
    QVideoWidget *m_videoWidget = nullptr;

    Corner m_corner = Corner::BottomRight;
    bool m_large = false;
    bool m_customMoved = false;
    bool m_dragging = false;
    bool m_dark = false;
    int m_bottomReserved = 88;
    QPoint m_dragOffset;
};

#endif // CASHFLOOD_VIEWS_VIDEOPIPOVERLAY_H
