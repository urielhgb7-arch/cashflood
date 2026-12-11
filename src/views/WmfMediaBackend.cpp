/**
 * @file WmfMediaBackend.cpp
 * @brief Implémentation du moteur Windows Media Foundation (IMFSourceReader + QAudioOutput + QImage).
 * @author Groupe 08
 */

#include "views/WmfMediaBackend.h"

#include <QAudio>
#include <QAudioOutput>
#include <QByteArray>
#include <QElapsedTimer>
#include <QIODevice>
#include <QLibrary>
#include <QMetaObject>
#include <QMutexLocker>
#include <QThread>

#include <algorithm>
#include <cstring>

#ifdef Q_OS_WIN
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#endif

/**
 * @brief Tampon circulaire thread-safe alimentant QAudioOutput en flux PCM 16 bits.
 */
class WmfMediaBackend::AudioQueueDevice : public QIODevice
{
public:
    explicit AudioQueueDevice(QObject *parent = nullptr)
        : QIODevice(parent)
    {
        open(QIODevice::ReadOnly);
    }

    void pushPcm(const char *data, int size)
    {
        if (size <= 0) {
            return;
        }
        QMutexLocker lock(&m_mutex);
        m_buffer.append(data, size);
    }

    void clearBuffer()
    {
        QMutexLocker lock(&m_mutex);
        m_buffer.clear();
    }

    int queuedBytes() const
    {
        QMutexLocker lock(&m_mutex);
        return m_buffer.size();
    }

    qint64 bytesAvailable() const override
    {
        QMutexLocker lock(&m_mutex);
        return m_buffer.size() + QIODevice::bytesAvailable();
    }

protected:
    qint64 readData(char *data, qint64 maxSize) override
    {
        QMutexLocker lock(&m_mutex);
        if (m_buffer.isEmpty()) {
            return 0;
        }
        const int toRead = static_cast<int>(qMin<qint64>(maxSize, m_buffer.size()));
        std::memcpy(data, m_buffer.constData(), static_cast<size_t>(toRead));
        m_buffer.remove(0, toRead);
        return toRead;
    }

    qint64 writeData(const char *, qint64) override
    {
        return 0;
    }

private:
    mutable QMutex m_mutex;
    QByteArray m_buffer;
};

namespace {

#ifdef Q_OS_WIN
struct WmfApi
{
    QLibrary mfplat;
    QLibrary mfrw;
    HRESULT (WINAPI *startup)(ULONG, DWORD) = nullptr;
    HRESULT (WINAPI *shutdown)() = nullptr;
    HRESULT (WINAPI *createAttributes)(IMFAttributes **, UINT32) = nullptr;
    HRESULT (WINAPI *createMediaType)(IMFMediaType **) = nullptr;
    HRESULT (WINAPI *createSourceReader)(LPCWSTR, IMFAttributes *, IMFSourceReader **) = nullptr;

    bool load()
    {
        if (startup != nullptr) {
            return true;
        }
        mfplat.setFileName(QStringLiteral("mfplat"));
        mfrw.setFileName(QStringLiteral("mfreadwrite"));
        if (!mfplat.load() || !mfrw.load()) {
            return false;
        }
        startup = reinterpret_cast<HRESULT (WINAPI *)(ULONG, DWORD)>(mfplat.resolve("MFStartup"));
        shutdown = reinterpret_cast<HRESULT (WINAPI *)()>(mfplat.resolve("MFShutdown"));
        createAttributes = reinterpret_cast<HRESULT (WINAPI *)(IMFAttributes **, UINT32)>(
            mfplat.resolve("MFCreateAttributes"));
        createMediaType = reinterpret_cast<HRESULT (WINAPI *)(IMFMediaType **)>(
            mfplat.resolve("MFCreateMediaType"));
        createSourceReader = reinterpret_cast<HRESULT (WINAPI *)(LPCWSTR, IMFAttributes *, IMFSourceReader **)>(
            mfrw.resolve("MFCreateSourceReaderFromURL"));
        return startup && shutdown && createAttributes && createMediaType && createSourceReader;
    }
};

// Rééchantillonnage linéaire simple sur PCM 16-bit signé (1 ou 2 canaux) pour vitesse 0.5x..2x
QByteArray resamplePcm16(const BYTE *srcBytes, int byteCount, int channels, double rate)
{
    if (qAbs(rate - 1.0) < 0.02 || channels <= 0 || byteCount < channels * 2) {
        return QByteArray(reinterpret_cast<const char *>(srcBytes), byteCount);
    }
    const int frameBytes = channels * 2;
    const int inFrames = byteCount / frameBytes;
    const int outFrames = qMax(1, static_cast<int>(inFrames / rate));
    const auto *src = reinterpret_cast<const qint16 *>(srcBytes);

    QByteArray out(outFrames * frameBytes, '\0');
    auto *dst = reinterpret_cast<qint16 *>(out.data());
    for (int f = 0; f < outFrames; ++f) {
        const int srcIdx = qBound(0, static_cast<int>(f * rate), inFrames - 1);
        for (int c = 0; c < channels; ++c) {
            dst[f * channels + c] = src[srcIdx * channels + c];
        }
    }
    return out;
}
#endif

} // namespace

WmfMediaBackend::WmfMediaBackend(QObject *parent)
    : QObject(parent)
    , m_audioDevice(new AudioQueueDevice(this))
{
}

WmfMediaBackend::~WmfMediaBackend()
{
    stop();
}

bool WmfMediaBackend::isAvailable()
{
#ifdef Q_OS_WIN
    static WmfApi api;
    return api.load();
#else
    return false;
#endif
}

bool WmfMediaBackend::openFile(const QString &filePath)
{
    stop();

    if (!isAvailable()) {
        return false;
    }

    m_stopRequested = false;
    m_playing = true;
    m_active = true;
    m_hasVideo = false;
    m_durationMs = 0;
    m_positionMs = 0;
    m_seekTargetMs = -1;
    m_audioDevice->clearBuffer();

    m_worker = QThread::create([this, filePath]() { workerMain(filePath); });
    connect(m_worker, &QThread::finished, m_worker, &QObject::deleteLater);
    m_worker->start();
    emit stateChanged(true);
    return true;
}

void WmfMediaBackend::play()
{
    if (!m_active) {
        return;
    }
    m_playing = true;
    if (m_audioOutput != nullptr && m_audioOutput->state() == QAudio::SuspendedState) {
        m_audioOutput->resume();
    }
    emit stateChanged(true);
}

void WmfMediaBackend::pause()
{
    if (!m_active) {
        return;
    }
    m_playing = false;
    if (m_audioOutput != nullptr && m_audioOutput->state() == QAudio::ActiveState) {
        m_audioOutput->suspend();
    }
    emit stateChanged(false);
}

void WmfMediaBackend::stop()
{
    m_stopRequested = true;
    m_playing = false;
    if (m_worker != nullptr) {
        m_worker->wait(3000);
        m_worker = nullptr;
    }
    m_active = false;
    m_hasVideo = false;
    teardownAudioOutput();
    m_audioDevice->clearBuffer();
    emit stateChanged(false);
}

void WmfMediaBackend::seekMs(qint64 posMs)
{
    const qint64 dur = m_durationMs.load();
    const qint64 clamped = (dur > 0) ? qBound<qint64>(0, posMs, dur) : qMax<qint64>(0, posMs);
    m_seekTargetMs = clamped;
    m_positionMs = clamped;
    emit positionChanged(clamped);
}

void WmfMediaBackend::setVolume(int percent)
{
    m_volumePercent = qBound(0, percent, 100);
    if (m_audioOutput != nullptr) {
        const qreal linear = m_muted ? 0.0 : (m_volumePercent.load() / 100.0);
        m_audioOutput->setVolume(QAudio::convertVolume(linear, QAudio::LogarithmicVolumeScale, QAudio::LinearVolumeScale));
    }
}

void WmfMediaBackend::setMuted(bool muted)
{
    m_muted = muted;
    setVolume(m_volumePercent.load());
}

void WmfMediaBackend::setPlaybackRate(double rate)
{
    const int milli = qBound(250, static_cast<int>(rate * 1000.0 + 0.5), 4000);
    m_rateMilli = milli;
}

bool WmfMediaBackend::isActive() const { return m_active.load(); }
bool WmfMediaBackend::isPlaying() const { return m_playing.load(); }
bool WmfMediaBackend::hasVideo() const { return m_hasVideo.load(); }
qint64 WmfMediaBackend::positionMs() const { return m_positionMs.load(); }
qint64 WmfMediaBackend::durationMs() const { return m_durationMs.load(); }
double WmfMediaBackend::playbackRate() const { return m_rateMilli.load() / 1000.0; }

void WmfMediaBackend::setupAudioOutput(int sampleRate, int channels)
{
    teardownAudioOutput();
    QAudioFormat fmt;
    fmt.setSampleRate(sampleRate);
    fmt.setChannelCount(channels);
    fmt.setSampleSize(16);
    fmt.setCodec(QStringLiteral("audio/pcm"));
    fmt.setByteOrder(QAudioFormat::LittleEndian);
    fmt.setSampleType(QAudioFormat::SignedInt);

    m_audioOutput = new QAudioOutput(fmt, this);
    m_audioOutput->setBufferSize(sampleRate * channels * 2 / 4);
    setVolume(m_volumePercent.load());
    m_audioOutput->start(m_audioDevice);
    if (!m_playing) {
        m_audioOutput->suspend();
    }
}

void WmfMediaBackend::teardownAudioOutput()
{
    if (m_audioOutput != nullptr) {
        m_audioOutput->stop();
        m_audioOutput->deleteLater();
        m_audioOutput = nullptr;
    }
}

void WmfMediaBackend::resetAudioBuffer()
{
    m_audioDevice->clearBuffer();
    if (m_audioOutput != nullptr) {
        m_audioOutput->reset();
        m_audioOutput->start(m_audioDevice);
        if (!m_playing) {
            m_audioOutput->suspend();
        }
    }
}

void WmfMediaBackend::workerMain(const QString &filePath)
{
#ifndef Q_OS_WIN
    Q_UNUSED(filePath)
    emit errorOccurred(QStringLiteral("Moteur WMF indisponible sur cette plateforme."));
    m_active = false;
#else
    const HRESULT hrCom = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    WmfApi api;
    if (!api.load() || FAILED(api.startup(MF_VERSION, 0))) {
        emit errorOccurred(QStringLiteral("Impossible d'initialiser Windows Media Foundation."));
        if (SUCCEEDED(hrCom)) {
            CoUninitialize();
        }
        m_active = false;
        return;
    }

    IMFAttributes *attrs = nullptr;
    api.createAttributes(&attrs, 1);
    if (attrs != nullptr) {
        attrs->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE);
    }

    IMFSourceReader *reader = nullptr;
    const std::wstring wpath = filePath.toStdWString();
    HRESULT hr = api.createSourceReader(wpath.c_str(), attrs, &reader);
    if (attrs != nullptr) {
        attrs->Release();
    }

    if (FAILED(hr) || reader == nullptr) {
        emit errorOccurred(QStringLiteral("Format vidéo/audio non pris en charge par Windows Media Foundation."));
        api.shutdown();
        if (SUCCEEDED(hrCom)) {
            CoUninitialize();
        }
        m_active = false;
        return;
    }

    // --- Détection et configuration du flux vidéo (RGB32) ---
    bool hasVid = false;
    int vidWidth = 0;
    int vidHeight = 0;
    INT32 vidStride = 0;

    auto updateVideoGeometry = [&]() {
        IMFMediaType *curVid = nullptr;
        if (FAILED(reader->GetCurrentMediaType(MF_SOURCE_READER_FIRST_VIDEO_STREAM, &curVid)) || curVid == nullptr) {
            return;
        }
        UINT64 frameSize = 0;
        if (SUCCEEDED(curVid->GetUINT64(MF_MT_FRAME_SIZE, &frameSize))) {
            vidWidth = static_cast<int>(frameSize >> 32);
            vidHeight = static_cast<int>(frameSize & 0xFFFFFFFFULL);
        }
        UINT32 uStride = 0;
        if (SUCCEEDED(curVid->GetUINT32(MF_MT_DEFAULT_STRIDE, &uStride))) {
            vidStride = static_cast<INT32>(uStride);
        } else {
            vidStride = vidWidth * 4;
        }
        hasVid = (vidWidth > 0 && vidHeight > 0);
        curVid->Release();
    };

    {
        IMFMediaType *reqVid = nullptr;
        api.createMediaType(&reqVid);
        if (reqVid != nullptr) {
            reqVid->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
            reqVid->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
            if (SUCCEEDED(reader->SetCurrentMediaType(MF_SOURCE_READER_FIRST_VIDEO_STREAM, nullptr, reqVid))) {
                updateVideoGeometry();
            }
            reqVid->Release();
        }
    }

    // --- Détection et configuration du flux audio (PCM 16-bit) ---
    bool hasAud = false;
    int sampleRate = 44100;
    int channels = 2;
    {
        IMFMediaType *reqAud = nullptr;
        api.createMediaType(&reqAud);
        if (reqAud != nullptr) {
            reqAud->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
            reqAud->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
            reqAud->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
            if (SUCCEEDED(reader->SetCurrentMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM, nullptr, reqAud))) {
                IMFMediaType *curAud = nullptr;
                if (SUCCEEDED(reader->GetCurrentMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM, &curAud)) && curAud != nullptr) {
                    UINT32 sr = 44100;
                    UINT32 ch = 2;
                    curAud->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, &sr);
                    curAud->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS, &ch);
                    sampleRate = static_cast<int>(sr);
                    channels = static_cast<int>(ch);
                    hasAud = true;
                    curAud->Release();
                }
            }
            reqAud->Release();
        }
    }

    if (!hasVid && !hasAud) {
        reader->Release();
        api.shutdown();
        if (SUCCEEDED(hrCom)) {
            CoUninitialize();
        }
        emit errorOccurred(QStringLiteral("Aucun flux audio ni vidéo décodable dans ce fichier."));
        m_active = false;
        return;
    }

    m_hasVideo = hasVid;
    emit videoAvailableChanged(hasVid);

    if (hasAud) {
        QMetaObject::invokeMethod(this, "setupAudioOutput", Qt::QueuedConnection,
                                  Q_ARG(int, sampleRate), Q_ARG(int, channels));
    }

    // --- Durée totale ---
    PROPVARIANT durVar;
    std::memset(&durVar, 0, sizeof(durVar));
    if (SUCCEEDED(reader->GetPresentationAttribute(MF_SOURCE_READER_MEDIASOURCE, MF_PD_DURATION, &durVar))) {
        if (durVar.vt == VT_UI8 || durVar.vt == VT_I8) {
            const qint64 durMs = static_cast<qint64>(durVar.uhVal.QuadPart / 10000ULL);
            m_durationMs = durMs;
            emit durationChanged(durMs);
        }
    }

    // --- Boucle de décodage synchronisée ---
    QElapsedTimer clock;
    clock.start();
    qint64 anchorMediaMs = 0;
    bool clockRunning = true;
    int lastRateMilli = m_rateMilli.load();
    bool reachedEof = false;

    const int audioBytesPerSec = qMax(1, sampleRate * channels * 2);

    while (!m_stopRequested.load()) {
        // Gestion Pause
        if (!m_playing.load()) {
            if (clockRunning) {
                anchorMediaMs += static_cast<qint64>(clock.elapsed() * (lastRateMilli / 1000.0));
                clockRunning = false;
            }
            if (m_seekTargetMs.load() >= 0) {
                // Seek possible même en pause pour rafraîchir l'aperçu vidéo
            } else {
                QThread::msleep(20);
                continue;
            }
        } else if (!clockRunning) {
            clock.restart();
            clockRunning = true;
        }

        // Gestion changement de vitesse en direct
        const int curRateMilli = m_rateMilli.load();
        if (curRateMilli != lastRateMilli) {
            if (clockRunning) {
                anchorMediaMs += static_cast<qint64>(clock.elapsed() * (lastRateMilli / 1000.0));
                clock.restart();
            }
            lastRateMilli = curRateMilli;
        }

        // Gestion Seek (-10s, +10s ou slider)
        const qint64 seekReq = m_seekTargetMs.exchange(-1);
        if (seekReq >= 0) {
            reader->Flush(MF_SOURCE_READER_ALL_STREAMS);
            PROPVARIANT posVar;
            std::memset(&posVar, 0, sizeof(posVar));
            posVar.vt = VT_I8;
            posVar.hVal.QuadPart = seekReq * 10000LL;
            reader->SetCurrentPosition(GUID_NULL, posVar);
            m_audioDevice->clearBuffer();
            QMetaObject::invokeMethod(this, "resetAudioBuffer", Qt::QueuedConnection);
            anchorMediaMs = seekReq;
            clock.restart();
            clockRunning = m_playing.load();
        }

        // Limitation douce du buffer audio (~0.35s max en avance)
        if (hasAud && m_playing.load() && m_audioDevice->queuedBytes() > (audioBytesPerSec * 35 / 100)) {
            QThread::msleep(10);
            continue;
        }

        DWORD streamIdx = 0;
        DWORD flags = 0;
        LONGLONG sampleTs = 0;
        IMFSample *sample = nullptr;
        const HRESULT hrRead = reader->ReadSample(
            MF_SOURCE_READER_ANY_STREAM, 0, &streamIdx, &flags, &sampleTs, &sample);

        if (FAILED(hrRead)) {
            if (sample != nullptr) {
                sample->Release();
            }
            break;
        }
        if (flags & MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED) {
            updateVideoGeometry();
        }
        if (flags & MF_SOURCE_READERF_ENDOFSTREAM) {
            if (sample != nullptr) {
                sample->Release();
            }
            reachedEof = true;
            break;
        }
        if (sample == nullptr) {
            continue;
        }

        const qint64 sampleMs = qMax<qint64>(0, sampleTs / 10000LL);

        IMFMediaBuffer *buf = nullptr;
        if (SUCCEEDED(sample->ConvertToContiguousBuffer(&buf)) && buf != nullptr) {
            // Détermine s'il s'agit d'un flux vidéo ou audio
            bool isVideoSample = false;
            if (hasVid) {
                IMFMediaType *mt = nullptr;
                if (SUCCEEDED(reader->GetCurrentMediaType(streamIdx, &mt)) && mt != nullptr) {
                    GUID major = GUID_NULL;
                    mt->GetGUID(MF_MT_MAJOR_TYPE, &major);
                    isVideoSample = (major == MFMediaType_Video);
                    mt->Release();
                }
            }

            if (isVideoSample) {
                const double rate = lastRateMilli / 1000.0;
                // Attente synchronisée jusqu'à l'instant de présentation de la frame
                while (!m_stopRequested.load() && m_playing.load() && m_seekTargetMs.load() < 0) {
                    const qint64 curPos = anchorMediaMs + static_cast<qint64>(clock.elapsed() * rate);
                    const qint64 waitRealMs = static_cast<qint64>((sampleMs - curPos) / rate);
                    if (waitRealMs <= 2) {
                        break;
                    }
                    QThread::msleep(static_cast<unsigned long>(qMin<qint64>(12, waitRealMs)));
                }

                // Lecture prioritaire via IMF2DBuffer::Lock2D pour obtenir le pas ligne exact du décodeur
                static const GUID kIidIMF2DBuffer = {
                    0x7dc9d5f9, 0x9ed9, 0x44ec, {0x9b, 0xbf, 0x06, 0x00, 0xbb, 0x58, 0x9f, 0xbb}
                };
                bool frameDecoded = false;
                IMF2DBuffer *buf2d = nullptr;
                if (SUCCEEDED(buf->QueryInterface(kIidIMF2DBuffer, reinterpret_cast<void **>(&buf2d)))
                    && buf2d != nullptr) {
                    BYTE *scan0 = nullptr;
                    LONG pitch2d = 0;
                    if (SUCCEEDED(buf2d->Lock2D(&scan0, &pitch2d)) && scan0 != nullptr && pitch2d != 0) {
                        const int absPitch = qAbs(static_cast<int>(pitch2d));
                        const int rowBytes = vidWidth * 4;
                        if (absPitch >= rowBytes) {
                            QImage copy(vidWidth, vidHeight, QImage::Format_RGB32);
                            for (int y = 0; y < vidHeight; ++y) {
                                const BYTE *srcRow = (pitch2d > 0)
                                                         ? (scan0 + y * absPitch)
                                                         : (scan0 + (vidHeight - 1 - y) * absPitch);
                                std::memcpy(copy.scanLine(y), srcRow, static_cast<size_t>(rowBytes));
                            }
                            emit frameReady(copy);
                            frameDecoded = true;
                        }
                        buf2d->Unlock2D();
                    }
                    buf2d->Release();
                }

                if (!frameDecoded) {
                    BYTE *raw = nullptr;
                    DWORD maxLen = 0;
                    DWORD curLen = 0;
                    if (SUCCEEDED(buf->Lock(&raw, &maxLen, &curLen)) && raw != nullptr && curLen > 0 && vidHeight > 0) {
                        int absStride = qAbs(vidStride) > 0 ? qAbs(vidStride) : (vidWidth * 4);
                        const int rowBytes = vidWidth * 4;
                        if ((static_cast<int>(curLen) % vidHeight) == 0) {
                            const int exactPitch = static_cast<int>(curLen) / vidHeight;
                            if (exactPitch >= rowBytes && exactPitch != absStride) {
                                absStride = exactPitch;
                            }
                        }
                        if (static_cast<int>(curLen) >= absStride * vidHeight && absStride >= rowBytes) {
                            QImage copy(vidWidth, vidHeight, QImage::Format_RGB32);
                            for (int y = 0; y < vidHeight; ++y) {
                                const BYTE *srcRow = (vidStride < 0)
                                                         ? (raw + (vidHeight - 1 - y) * absStride)
                                                         : (raw + y * absStride);
                                std::memcpy(copy.scanLine(y), srcRow, static_cast<size_t>(rowBytes));
                            }
                            emit frameReady(copy);
                        }
                        buf->Unlock();
                    }
                }
                m_positionMs = sampleMs;
                emit positionChanged(sampleMs);
            } else if (hasAud) {
                BYTE *raw = nullptr;
                DWORD maxLen = 0;
                DWORD curLen = 0;
                if (SUCCEEDED(buf->Lock(&raw, &maxLen, &curLen)) && raw != nullptr && curLen > 0) {
                    const double rate = lastRateMilli / 1000.0;
                    const QByteArray pcm = resamplePcm16(raw, static_cast<int>(curLen), channels, rate);
                    m_audioDevice->pushPcm(pcm.constData(), pcm.size());
                    if (!hasVid) {
                        m_positionMs = sampleMs;
                        emit positionChanged(sampleMs);
                    }
                    buf->Unlock();
                }
            }
            buf->Release();
        }
        sample->Release();
    }

    // Laisse finir le tampon audio si lecture terminée naturellement
    if (reachedEof && !m_stopRequested.load() && hasAud) {
        int guard = 0;
        while (!m_stopRequested.load() && m_audioDevice->queuedBytes() > 0 && guard < 40) {
            QThread::msleep(15);
            ++guard;
        }
    }

    reader->Release();
    api.shutdown();
    if (SUCCEEDED(hrCom)) {
        CoUninitialize();
    }

    const bool finishedNaturally = (reachedEof && !m_stopRequested.load());
    m_playing = false;
    m_active = false;
    if (finishedNaturally) {
        emit stateChanged(false);
        emit endOfMedia();
    }
#endif
}
