/**
 * @file MediaPlayerWidget.h
 * @brief Lecteur audio et vidéo style Windows Media ancré en bas, avec réglage des relais radio et sortie vidéo PiP.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_MEDIAPLAYERWIDGET_H
#define CASHFLOOD_VIEWS_MEDIAPLAYERWIDGET_H

#include <QList>
#include <QMediaPlayer>
#include <QString>
#include <QUrl>
#include <QWidget>

class QFrame;
class QLabel;
class QMenu;
class QPushButton;
class QSlider;
class SettingsService;
class VideoPipOverlay;

/**
 * @brief Station radio rattachée à un relais (bouquet ou serveur personnalisé).
 */
struct RadioStation
{
    QString relay;
    QString title;
    QString subtitle;
    QUrl url;
    bool custom = false;
};

/**
 * @brief Barre lecteur audio/vidéo permanente en bas de l'application (style Windows Media).
 */
class MediaPlayerWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MediaPlayerWidget(QWidget *parent = nullptr);

    void setSettingsService(SettingsService *settings);
    void setVideoPipOverlay(VideoPipOverlay *pipOverlay);
    void setDarkTheme(bool dark);

    const QList<RadioStation> &stations() const;
    void addCustomStation(const RadioStation &station);
    void removeCustomStation(int index);

public slots:
    void openStationSettings();

private slots:
    void onPlayPause();
    void onStop();
    void onPrevStation();
    void onNextStation();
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
    void initDefaultStations();
    void loadCustomStations();
    void saveCustomStations() const;
    void rebuildSourceMenu();
    void playStation(int index);
    void playMedia(const QUrl &url, const QString &title, const QString &subtitle);
    void refreshIcons();

    QMediaPlayer *m_player = nullptr;
    SettingsService *m_settings = nullptr;
    VideoPipOverlay *m_videoPip = nullptr;

    QFrame *m_artBox = nullptr;
    QLabel *m_artIcon = nullptr;
    QLabel *m_titleLabel = nullptr;
    QLabel *m_subtitleLabel = nullptr;
    QPushButton *m_sourceBtn = nullptr;
    QMenu *m_sourceMenu = nullptr;
    QPushButton *m_stationSettingsBtn = nullptr;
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

    QList<RadioStation> m_stations;
    int m_currentStation = 0;
    QString m_activeTitle;
    bool m_dark = false;
    bool m_seeking = false;
    bool m_hasVideo = false;
};

#endif // CASHFLOOD_VIEWS_MEDIAPLAYERWIDGET_H
