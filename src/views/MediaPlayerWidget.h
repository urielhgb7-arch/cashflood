/**
 * @file MediaPlayerWidget.h
 * @brief Mini-lecteur audio et vidéo non bloquant pour écouter musique ou actualités financières.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_MEDIAPLAYERWIDGET_H
#define CASHFLOOD_VIEWS_MEDIAPLAYERWIDGET_H

#include <QMediaPlayer>
#include <QWidget>

class QComboBox;
class QLabel;
class QPushButton;
class QSlider;
class QVideoWidget;

/**
 * @brief Lecteur audio/vidéo intégré à la fenêtre principale permettant d'écouter
 *        une radio d'actualités/musique ou de lire des fichiers locaux (MP3, WAV, MP4)
 *        tout en gérant ses finances.
 */
class MediaPlayerWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MediaPlayerWidget(QWidget *parent = nullptr);

signals:
    void closeRequested();

private slots:
    void onPlayPause();
    void onStop();
    void onOpenFile();
    void onOpenUrl();
    void onPresetActivated(int index);
    void onStateChanged(QMediaPlayer::State state);
    void onMediaStatusChanged(QMediaPlayer::MediaStatus status);
    void onPositionChanged(qint64 posMs);
    void onDurationChanged(qint64 durMs);
    void onVideoAvailableChanged(bool available);

private:
    void playMedia(const QUrl &url, const QString &title);

    QMediaPlayer *m_player = nullptr;
    QVideoWidget *m_videoWidget = nullptr;
    QComboBox *m_presetCombo = nullptr;
    QPushButton *m_playBtn = nullptr;
    QPushButton *m_muteBtn = nullptr;
    QSlider *m_seekSlider = nullptr;
    QSlider *m_volumeSlider = nullptr;
    QLabel *m_titleLabel = nullptr;
    QLabel *m_timeLabel = nullptr;
    bool m_seeking = false;
};

#endif // CASHFLOOD_VIEWS_MEDIAPLAYERWIDGET_H
