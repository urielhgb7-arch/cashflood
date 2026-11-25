/**
 * @file MediaPlayerWidget.h
 * @brief Lecteur audio et vidéo Windows-style complet : multi-fichiers, playlist, ±10s,
 *        vitesse 0.5x..2x, relais radio et fenêtre vidéo Picture-in-Picture.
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
class WmfMediaBackend;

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
 * @brief Élément de la file de lecture audio/vidéo (fichier local ou flux réseau).
 */
struct MediaTrack
{
    QUrl url;
    QString title;
    QString subtitle;
    bool isLocalFile = false;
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
    void openPlaylistDialog();
    void onRewind10s();
    void onForward10s();
    void onPlayPause();

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private slots:
    void onStop();
    void onPrevItem();
    void onNextItem();
    void onCycleSpeed();
    void onOpenFiles(bool replaceQueue = true);
    void onOpenUrl();
    void onToggleVideo(bool checked);
    void onQtStateChanged(QMediaPlayer::State state);
    void onQtMediaStatusChanged(QMediaPlayer::MediaStatus status);
    void onPositionChanged(qint64 posMs);
    void onDurationChanged(qint64 durMs);
    void onVideoAvailableChanged(bool available);
    void onMuteToggled(bool muted);
    void onVolumeChanged(int value);
    void handleMediaEnded();

private:
    void initDefaultStations();
    void loadCustomStations();
    void saveCustomStations() const;
    void rebuildSourceMenu();
    void updatePlaylistBadge();
    void enqueueFiles(const QStringList &paths, bool replaceQueue);
    void playPlaylistIndex(int index);
    void playStation(int index);
    void playMedia(const QUrl &url, const QString &title, const QString &subtitle);
    void stopActiveBackends();
    void refreshIcons();
    bool usingWmf() const;
    bool isCurrentlyPlaying() const;

    QMediaPlayer *m_player = nullptr;
    WmfMediaBackend *m_wmf = nullptr;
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
    QPushButton *m_rewindBtn = nullptr;
    QPushButton *m_playBtn = nullptr;
    QPushButton *m_forwardBtn = nullptr;
    QPushButton *m_nextBtn = nullptr;
    QPushButton *m_stopBtn = nullptr;
    QPushButton *m_speedBtn = nullptr;
    QPushButton *m_fileBtn = nullptr;
    QPushButton *m_urlBtn = nullptr;
    QPushButton *m_playlistBtn = nullptr;
    QPushButton *m_videoBtn = nullptr;
    QPushButton *m_muteBtn = nullptr;
    QSlider *m_seekSlider = nullptr;
    QSlider *m_volumeSlider = nullptr;
    QLabel *m_elapsedLabel = nullptr;
    QLabel *m_durationLabel = nullptr;

    QList<RadioStation> m_stations;
    int m_currentStation = 0;

    QList<MediaTrack> m_playlist;
    int m_currentTrack = -1;
    bool m_radioMode = true;
    bool m_loopPlaylist = false;
    bool m_shufflePlaylist = false;
    double m_playbackRate = 1.0;

    QString m_activeTitle;
    bool m_dark = false;
    bool m_seeking = false;
    bool m_hasVideo = false;
};

#endif // CASHFLOOD_VIEWS_MEDIAPLAYERWIDGET_H
