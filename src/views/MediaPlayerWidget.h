/**
 * @file MediaPlayerWidget.h
 * @brief Lecteur audio et vidéo inspiré du lecteur Windows Media, ancré en bas de fenêtre.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_MEDIAPLAYERWIDGET_H
#define CASHFLOOD_VIEWS_MEDIAPLAYERWIDGET_H

#include <QMediaPlayer>
#include <QStringList>
#include <QUrl>
#include <QWidget>

class QFrame;
class QLabel;
class QMenu;
class QPushButton;
class QSlider;
class QVideoWidget;

/**
 * @brief Barre lecteur audio/vidéo permanente en bas de l'application (style Windows Media).
 *        Regroupe métadonnées + pochette à gauche, contrôles de lecture et barre de temps
 *        au centre, source/vidéo/volume à droite.
 */
class MediaPlayerWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MediaPlayerWidget(QWidget *parent = nullptr);

    void setDarkTheme(bool dark);

signals:
    void dockHeightChanged();

private slots:
    void onPlayPause();
    void onStop();
    void onPrevPreset();
    void onNextPreset();
    void onOpenFile();
    void onOpenUrl();
    void onToggleVideo(bool checked);
    void onStateChanged(QMediaPlayer::State state);
    void onMediaStatusChanged(QMediaPlayer::MediaStatus status);
    void onPositionChanged(qint64 posMs);
    void onDurationChanged(qint64 durMs);
    void onVideoAvailableChanged(bool available);
    void onMuteToggled(bool muted);
    void onVolumeChanged(int value);

private:
    struct PresetStation {
        QString title;
        QString subtitle;
        QUrl url;
    };

    void playPreset(int index);
    void playMedia(const QUrl &url, const QString &title, const QString &subtitle);
    void refreshIcons();

    QMediaPlayer *m_player = nullptr;
    QVideoWidget *m_videoWidget = nullptr;
    QFrame *m_artBox = nullptr;
    QLabel *m_artIcon = nullptr;
    QLabel *m_titleLabel = nullptr;
    QLabel *m_subtitleLabel = nullptr;
    QPushButton *m_sourceBtn = nullptr;
    QPushButton *m_prevBtn = nullptr;
    QPushButton *m_playBtn = nullptr;
    QPushButton *m_nextBtn = nullptr;
    QPushButton *m_stopBtn = nullptr;
    QPushButton *m_fileBtn = nullptr;
    QPushButton *m_urlBtn = nullptr;
    QPushButton *m_videoBtn = nullptr;
    QPushButton *m_muteBtn = nullptr;
    QSlider *m_seekSlider = nullptr;
    QSlider *m_volumeSlider = nullptr;
    QLabel *m_elapsedLabel = nullptr;
    QLabel *m_durationLabel = nullptr;

    QList<PresetStation> m_presets;
    int m_currentPreset = 0;
    bool m_dark = false;
    bool m_seeking = false;
    bool m_hasVideo = false;
};

#endif // CASHFLOOD_VIEWS_MEDIAPLAYERWIDGET_H
