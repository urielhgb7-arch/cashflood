/**
 * @file WmfMediaBackend.h
 * @brief Moteur de lecture audio/vidéo natif Windows Media Foundation (sans pack DirectShow requis).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_WMFMEDIABACKEND_H
#define CASHFLOOD_VIEWS_WMFMEDIABACKEND_H

#include <QAudioFormat>
#include <QImage>
#include <QMutex>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QThread>
#include <atomic>

class QIODevice;
class QAudioOutput;

/**
 * @brief Lit de façon asynchrone les vidéos et audios locaux (MP4, MOV, MKV, WEBM, AVI, WMV, MP3, M4A, WAV)
 *        via Windows Media Foundation (IMFSourceReader), avec sauts ±10s, vitesse variable et synchronisation audio.
 */
class WmfMediaBackend : public QObject
{
    Q_OBJECT

public:
    explicit WmfMediaBackend(QObject *parent = nullptr);
    ~WmfMediaBackend() override;

    static bool isAvailable();

    bool openFile(const QString &filePath);
    void play();
    void pause();
    void stop();
    void seekMs(qint64 posMs);
    void setVolume(int percent);
    void setMuted(bool muted);
    void setPlaybackRate(double rate);

    bool isActive() const;
    bool isPlaying() const;
    bool hasVideo() const;
    qint64 positionMs() const;
    qint64 durationMs() const;
    double playbackRate() const;

signals:
    void frameReady(const QImage &frame);
    void durationChanged(qint64 durMs);
    void positionChanged(qint64 posMs);
    void videoAvailableChanged(bool available);
    void stateChanged(bool playing);
    void endOfMedia();
    void errorOccurred(const QString &message);

private slots:
    void setupAudioOutput(int sampleRate, int channels);
    void teardownAudioOutput();
    void resetAudioBuffer();

private:
    class AudioQueueDevice;

    void workerMain(const QString &filePath);

    QPointer<QThread> m_worker;
    AudioQueueDevice *m_audioDevice = nullptr;
    QAudioOutput *m_audioOutput = nullptr;

    std::atomic<bool> m_stopRequested{false};
    std::atomic<bool> m_playing{false};
    std::atomic<bool> m_active{false};
    std::atomic<bool> m_hasVideo{false};
    std::atomic<bool> m_muted{false};
    std::atomic<int> m_volumePercent{70};
    std::atomic<qint64> m_durationMs{0};
    std::atomic<qint64> m_positionMs{0};
    std::atomic<qint64> m_seekTargetMs{-1};
    std::atomic<int> m_rateMilli{1000};
};

#endif // CASHFLOOD_VIEWS_WMFMEDIABACKEND_H
