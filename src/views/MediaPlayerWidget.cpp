/**
 * @file MediaPlayerWidget.cpp
 * @brief Implémentation du lecteur audio et vidéo intégré (QMediaPlayer + QVideoWidget).
 * @author Groupe 08
 */

#include "views/MediaPlayerWidget.h"

#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QMediaContent>
#include <QPushButton>
#include <QSlider>
#include <QUrl>
#include <QVBoxLayout>
#include <QVariant>
#include <QVideoWidget>

namespace {

QString formatTimeMs(qint64 ms)
{
    if (ms <= 0) {
        return QStringLiteral("00:00");
    }
    const qint64 totalSec = ms / 1000;
    const qint64 mins = totalSec / 60;
    const qint64 secs = totalSec % 60;
    return QStringLiteral("%1:%2")
        .arg(mins, 2, 10, QLatin1Char('0'))
        .arg(secs, 2, 10, QLatin1Char('0'));
}

} // namespace

MediaPlayerWidget::MediaPlayerWidget(QWidget *parent)
    : QWidget(parent)
    , m_player(new QMediaPlayer(this))
{
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(16, 4, 16, 10);
    outer->setSpacing(6);

    auto *card = new QFrame(this);
    card->setProperty("card", true);
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(14, 10, 14, 10);
    cardLayout->setSpacing(8);

    // Zone vidéo affichée automatiquement uniquement lorsqu'un flux vidéo est détecté
    m_videoWidget = new QVideoWidget(card);
    m_videoWidget->setMinimumHeight(210);
    m_videoWidget->setMaximumHeight(280);
    m_videoWidget->setVisible(false);
    m_player->setVideoOutput(m_videoWidget);

    // Barre de contrôles principale
    auto *controls = new QHBoxLayout();
    controls->setSpacing(8);

    m_presetCombo = new QComboBox(card);
    m_presetCombo->setMinimumWidth(210);
    m_presetCombo->addItem(QStringLiteral("Flux & Ambiances..."), QString());
    m_presetCombo->addItem(QStringLiteral("France Info (Actualités & Éco)"),
                           QStringLiteral("https://icecast.radiofrance.fr/franceinfo-midfi.mp3"));
    m_presetCombo->addItem(QStringLiteral("SomaFM Groove Salad (Musique Focus)"),
                           QStringLiteral("https://ice1.somafm.com/groovesalad-128-mp3"));
    m_presetCombo->addItem(QStringLiteral("SomaFM Lush (Ambiance calme)"),
                           QStringLiteral("https://ice1.somafm.com/lush-128-mp3"));

    auto *fileBtn = new QPushButton(QStringLiteral("Fichier..."), card);
    fileBtn->setCursor(Qt::PointingHandCursor);
    auto *urlBtn = new QPushButton(QStringLiteral("URL..."), card);
    urlBtn->setCursor(Qt::PointingHandCursor);

    m_playBtn = new QPushButton(QStringLiteral("Lire"), card);
    m_playBtn->setProperty("primary", true);
    m_playBtn->setCursor(Qt::PointingHandCursor);

    auto *stopBtn = new QPushButton(QStringLiteral("Stop"), card);
    stopBtn->setCursor(Qt::PointingHandCursor);

    m_titleLabel = new QLabel(QStringLiteral("Choisissez une radio ou un fichier audio/vidéo"), card);
    m_titleLabel->setProperty("muted", true);

    m_seekSlider = new QSlider(Qt::Horizontal, card);
    m_seekSlider->setRange(0, 0);
    m_seekSlider->setEnabled(false);

    m_timeLabel = new QLabel(QStringLiteral("00:00"), card);
    m_timeLabel->setProperty("muted", true);

    m_muteBtn = new QPushButton(QStringLiteral("Son"), card);
    m_muteBtn->setCheckable(true);
    m_muteBtn->setProperty("segment", true);
    m_muteBtn->setCursor(Qt::PointingHandCursor);

    m_volumeSlider = new QSlider(Qt::Horizontal, card);
    m_volumeSlider->setRange(0, 100);
    m_volumeSlider->setValue(70);
    m_volumeSlider->setFixedWidth(90);
    m_player->setVolume(70);

    auto *closeBtn = new QPushButton(QStringLiteral("Fermer"), card);
    closeBtn->setCursor(Qt::PointingHandCursor);

    controls->addWidget(m_presetCombo);
    controls->addWidget(fileBtn);
    controls->addWidget(urlBtn);
    controls->addWidget(m_playBtn);
    controls->addWidget(stopBtn);
    controls->addWidget(m_titleLabel, 1);
    controls->addWidget(m_seekSlider, 1);
    controls->addWidget(m_timeLabel);
    controls->addWidget(m_muteBtn);
    controls->addWidget(m_volumeSlider);
    controls->addWidget(closeBtn);

    cardLayout->addWidget(m_videoWidget);
    cardLayout->addLayout(controls);
    outer->addWidget(card);

    connect(m_presetCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &MediaPlayerWidget::onPresetActivated);
    connect(fileBtn, &QPushButton::clicked, this, &MediaPlayerWidget::onOpenFile);
    connect(urlBtn, &QPushButton::clicked, this, &MediaPlayerWidget::onOpenUrl);
    connect(m_playBtn, &QPushButton::clicked, this, &MediaPlayerWidget::onPlayPause);
    connect(stopBtn, &QPushButton::clicked, this, &MediaPlayerWidget::onStop);
    connect(closeBtn, &QPushButton::clicked, this, &MediaPlayerWidget::closeRequested);

    connect(m_muteBtn, &QPushButton::toggled, m_player, &QMediaPlayer::setMuted);
    connect(m_volumeSlider, &QSlider::valueChanged, m_player, &QMediaPlayer::setVolume);
    connect(m_seekSlider, &QSlider::sliderPressed, this, [this]() { m_seeking = true; });
    connect(m_seekSlider, &QSlider::sliderReleased, this, [this]() {
        m_seeking = false;
        m_player->setPosition(m_seekSlider->value());
    });

    connect(m_player, &QMediaPlayer::stateChanged, this, &MediaPlayerWidget::onStateChanged);
    connect(m_player, &QMediaPlayer::mediaStatusChanged, this, &MediaPlayerWidget::onMediaStatusChanged);
    connect(m_player, &QMediaPlayer::positionChanged, this, &MediaPlayerWidget::onPositionChanged);
    connect(m_player, &QMediaPlayer::durationChanged, this, &MediaPlayerWidget::onDurationChanged);
    connect(m_player, &QMediaPlayer::videoAvailableChanged,
            this, &MediaPlayerWidget::onVideoAvailableChanged);
    connect(m_player, qOverload<QMediaPlayer::Error>(&QMediaPlayer::error),
            this, [this](QMediaPlayer::Error) {
                m_titleLabel->setText(QStringLiteral("Lecture impossible : %1").arg(m_player->errorString()));
            });
}

void MediaPlayerWidget::onPlayPause()
{
    if (m_player->state() == QMediaPlayer::PlayingState) {
        m_player->pause();
    } else if (m_player->media().isNull()) {
        // Démarre par défaut la radio d'actualités France Info si rien n'est encore chargé
        m_presetCombo->setCurrentIndex(1);
    } else {
        m_player->play();
    }
}

void MediaPlayerWidget::onStop()
{
    m_player->stop();
    m_videoWidget->setVisible(false);
}

void MediaPlayerWidget::onOpenFile()
{
    const QString path = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("Ouvrir un fichier audio ou vidéo"),
        QString(),
        QStringLiteral("Médias (*.mp3 *.wav *.ogg *.m4a *.mp4 *.avi *.mkv *.wmv *.webm);;Tous (*.*)"));
    if (path.isEmpty()) {
        return;
    }
    playMedia(QUrl::fromLocalFile(path), QFileInfo(path).fileName());
}

void MediaPlayerWidget::onOpenUrl()
{
    bool ok = false;
    const QString urlStr = QInputDialog::getText(
        this,
        QStringLiteral("Ouvrir un flux audio ou vidéo"),
        QStringLiteral("URL du flux (radio MP3, vidéo directe...) :"),
        QLineEdit::Normal,
        QString(),
        &ok);
    if (!ok || urlStr.trimmed().isEmpty()) {
        return;
    }
    const QUrl url(urlStr.trimmed());
    playMedia(url, url.host().isEmpty() ? urlStr.trimmed() : url.host());
}

void MediaPlayerWidget::onPresetActivated(int index)
{
    const QString urlStr = m_presetCombo->itemData(index).toString();
    if (urlStr.isEmpty()) {
        return;
    }
    playMedia(QUrl(urlStr), m_presetCombo->itemText(index));
}

void MediaPlayerWidget::playMedia(const QUrl &url, const QString &title)
{
    m_titleLabel->setText(title);
    m_videoWidget->setVisible(false);
    m_player->setMedia(QMediaContent(url));
    m_player->play();
}

void MediaPlayerWidget::onStateChanged(QMediaPlayer::State state)
{
    m_playBtn->setText(state == QMediaPlayer::PlayingState ? QStringLiteral("Pause")
                                                           : QStringLiteral("Lire"));
}

void MediaPlayerWidget::onMediaStatusChanged(QMediaPlayer::MediaStatus status)
{
    if (status == QMediaPlayer::BufferingMedia || status == QMediaPlayer::LoadingMedia) {
        m_timeLabel->setText(QStringLiteral("Chargement..."));
    }
}

void MediaPlayerWidget::onPositionChanged(qint64 posMs)
{
    if (!m_seeking && m_seekSlider->maximum() > 0) {
        m_seekSlider->setValue(static_cast<int>(posMs));
    }
    const qint64 dur = m_player->duration();
    if (dur > 0) {
        m_timeLabel->setText(QStringLiteral("%1 / %2").arg(formatTimeMs(posMs), formatTimeMs(dur)));
    } else if (m_player->state() == QMediaPlayer::PlayingState) {
        m_timeLabel->setText(QStringLiteral("En direct · %1").arg(formatTimeMs(posMs)));
    }
}

void MediaPlayerWidget::onDurationChanged(qint64 durMs)
{
    const bool seekable = (durMs > 0);
    m_seekSlider->setEnabled(seekable);
    m_seekSlider->setRange(0, seekable ? static_cast<int>(durMs) : 0);
}

void MediaPlayerWidget::onVideoAvailableChanged(bool available)
{
    m_videoWidget->setVisible(available);
}
