/**
 * @file MediaPlayerWidget.cpp
 * @brief Implémentation du lecteur audio/vidéo style Windows Media ancré en bas.
 * @author Groupe 08
 */

#include "views/MediaPlayerWidget.h"

#include "views/UiIcons.h"

#include <QAction>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QSlider>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariant>
#include <QVideoWidget>

namespace {

QString formatTimeMs(qint64 ms)
{
    if (ms < 0) {
        return QStringLiteral("00:00");
    }
    const qint64 secs = ms / 1000;
    const qint64 mins = secs / 60;
    const qint64 rem = secs % 60;
    return QStringLiteral("%1:%2")
        .arg(mins, 2, 10, QLatin1Char('0'))
        .arg(rem, 2, 10, QLatin1Char('0'));
}

QPushButton *makeTransportBtn(const QString &tooltip, QWidget *parent)
{
    auto *btn = new QPushButton(parent);
    btn->setProperty("mediaIcon", true);
    btn->setFixedSize(32, 32);
    btn->setIconSize(QSize(15, 15));
    btn->setCursor(Qt::PointingHandCursor);
    btn->setToolTip(tooltip);
    return btn;
}

} // namespace

MediaPlayerWidget::MediaPlayerWidget(QWidget *parent)
    : QWidget(parent)
    , m_player(new QMediaPlayer(this))
{
    m_presets = {
        {QStringLiteral("France Info"),
         QStringLiteral("Actualités & Économie · En direct"),
         QUrl(QStringLiteral("https://icecast.radiofrance.fr/franceinfo-midfi.mp3"))},
        {QStringLiteral("SomaFM Groove Salad"),
         QStringLiteral("Musique Focus · Ambient / Downtempo"),
         QUrl(QStringLiteral("https://ice1.somafm.com/groovesalad-128-mp3"))},
        {QStringLiteral("SomaFM Lush"),
         QStringLiteral("Ambiance calme · Voix & Électro"),
         QUrl(QStringLiteral("https://ice1.somafm.com/lush-128-mp3"))}
    };

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    // Scène vidéo repliable juste au-dessus du dock quand une vidéo est lue
    m_videoWidget = new QVideoWidget(this);
    m_videoWidget->setMinimumHeight(200);
    m_videoWidget->setMaximumHeight(260);
    m_videoWidget->setVisible(false);
    m_player->setVideoOutput(m_videoWidget);
    outer->addWidget(m_videoWidget);

    // Dock inférieur style Windows 11 Media Player
    auto *dock = new QFrame(this);
    dock->setObjectName(QStringLiteral("mediaDock"));
    dock->setFixedHeight(74);

    auto *dockLayout = new QHBoxLayout(dock);
    dockLayout->setContentsMargins(18, 8, 18, 8);
    dockLayout->setSpacing(16);

    // === 1. Zone gauche : Pochette + Titre/Sous-titre + Sélecteur de flux ===
    auto *leftBox = new QHBoxLayout();
    leftBox->setSpacing(12);

    m_artBox = new QFrame(dock);
    m_artBox->setObjectName(QStringLiteral("mediaArt"));
    m_artBox->setFixedSize(44, 44);
    auto *artLay = new QHBoxLayout(m_artBox);
    artLay->setContentsMargins(0, 0, 0, 0);
    m_artIcon = new QLabel(m_artBox);
    m_artIcon->setAlignment(Qt::AlignCenter);
    m_artIcon->setStyleSheet(QStringLiteral("background: transparent; border: none;"));
    artLay->addWidget(m_artIcon);

    auto *metaCol = new QVBoxLayout();
    metaCol->setSpacing(2);
    metaCol->setContentsMargins(0, 2, 0, 2);

    m_titleLabel = new QLabel(m_presets.first().title, dock);
    m_titleLabel->setObjectName(QStringLiteral("mediaTitle"));
    m_titleLabel->setMinimumWidth(140);
    m_titleLabel->setMaximumWidth(230);

    m_subtitleLabel = new QLabel(QStringLiteral("Prêt · Cliquez sur Lecture"), dock);
    m_subtitleLabel->setObjectName(QStringLiteral("mediaSubtitle"));
    m_subtitleLabel->setMinimumWidth(140);
    m_subtitleLabel->setMaximumWidth(230);

    metaCol->addWidget(m_titleLabel);
    metaCol->addWidget(m_subtitleLabel);

    m_sourceBtn = new QPushButton(QStringLiteral("Radios ▾"), dock);
    m_sourceBtn->setObjectName(QStringLiteral("mediaSourceBtn"));
    m_sourceBtn->setCursor(Qt::PointingHandCursor);
    m_sourceBtn->setToolTip(QStringLiteral("Choisir une radio financière, musicale ou un média"));

    auto *sourceMenu = new QMenu(m_sourceBtn);
    for (int i = 0; i < m_presets.size(); ++i) {
        const PresetStation &st = m_presets.at(i);
        QAction *act = sourceMenu->addAction(QStringLiteral("%1 — %2").arg(st.title, st.subtitle));
        connect(act, &QAction::triggered, this, [this, i]() { playPreset(i); });
    }
    sourceMenu->addSeparator();
    QAction *fileMenuAct = sourceMenu->addAction(QStringLiteral("Ouvrir un fichier audio/vidéo..."));
    connect(fileMenuAct, &QAction::triggered, this, &MediaPlayerWidget::onOpenFile);
    QAction *urlMenuAct = sourceMenu->addAction(QStringLiteral("Ouvrir une URL / flux..."));
    connect(urlMenuAct, &QAction::triggered, this, &MediaPlayerWidget::onOpenUrl);
    m_sourceBtn->setMenu(sourceMenu);

    leftBox->addWidget(m_artBox);
    leftBox->addLayout(metaCol);
    leftBox->addWidget(m_sourceBtn);

    // === 2. Zone centrale : Commandes de transport + Barre de progression ===
    auto *centerCol = new QVBoxLayout();
    centerCol->setSpacing(4);
    centerCol->setContentsMargins(0, 0, 0, 0);

    auto *transportRow = new QHBoxLayout();
    transportRow->setSpacing(10);
    transportRow->addStretch();

    m_prevBtn = makeTransportBtn(QStringLiteral("Station précédente"), dock);
    m_playBtn = new QPushButton(dock);
    m_playBtn->setObjectName(QStringLiteral("mediaPlayBtn"));
    m_playBtn->setFixedSize(36, 36);
    m_playBtn->setIconSize(QSize(16, 16));
    m_playBtn->setCursor(Qt::PointingHandCursor);
    m_playBtn->setToolTip(QStringLiteral("Lecture / Pause"));

    m_nextBtn = makeTransportBtn(QStringLiteral("Station suivante"), dock);
    m_stopBtn = makeTransportBtn(QStringLiteral("Arrêter"), dock);

    transportRow->addWidget(m_prevBtn);
    transportRow->addWidget(m_playBtn);
    transportRow->addWidget(m_nextBtn);
    transportRow->addWidget(m_stopBtn);
    transportRow->addStretch();

    auto *timelineRow = new QHBoxLayout();
    timelineRow->setSpacing(8);

    m_elapsedLabel = new QLabel(QStringLiteral("00:00"), dock);
    m_elapsedLabel->setProperty("mediaTime", true);
    m_elapsedLabel->setMinimumWidth(36);
    m_elapsedLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    m_seekSlider = new QSlider(Qt::Horizontal, dock);
    m_seekSlider->setObjectName(QStringLiteral("mediaSeekSlider"));
    m_seekSlider->setRange(0, 0);
    m_seekSlider->setEnabled(false);

    m_durationLabel = new QLabel(QStringLiteral("LIVE"), dock);
    m_durationLabel->setObjectName(QStringLiteral("mediaLiveBadge"));
    m_durationLabel->setMinimumWidth(38);
    m_durationLabel->setAlignment(Qt::AlignCenter);

    timelineRow->addWidget(m_elapsedLabel);
    timelineRow->addWidget(m_seekSlider, 1);
    timelineRow->addWidget(m_durationLabel);

    centerCol->addLayout(transportRow);
    centerCol->addLayout(timelineRow);

    // === 3. Zone droite : Fichier / URL / Vidéo / Volume ===
    auto *rightBox = new QHBoxLayout();
    rightBox->setSpacing(6);

    m_fileBtn = makeTransportBtn(QStringLiteral("Ouvrir un fichier audio ou vidéo (MP3, MP4, WAV...)"), dock);
    m_urlBtn = makeTransportBtn(QStringLiteral("Lire un flux réseau depuis une URL"), dock);

    m_videoBtn = makeTransportBtn(QStringLiteral("Afficher ou masquer la fenêtre vidéo"), dock);
    m_videoBtn->setCheckable(true);
    m_videoBtn->setEnabled(false);

    m_muteBtn = makeTransportBtn(QStringLiteral("Couper / rétablir le son"), dock);
    m_muteBtn->setCheckable(true);

    m_volumeSlider = new QSlider(Qt::Horizontal, dock);
    m_volumeSlider->setObjectName(QStringLiteral("mediaVolumeSlider"));
    m_volumeSlider->setRange(0, 100);
    m_volumeSlider->setValue(70);
    m_volumeSlider->setFixedWidth(88);
    m_player->setVolume(70);

    rightBox->addStretch();
    rightBox->addWidget(m_fileBtn);
    rightBox->addWidget(m_urlBtn);
    rightBox->addWidget(m_videoBtn);
    rightBox->addSpacing(6);
    rightBox->addWidget(m_muteBtn);
    rightBox->addWidget(m_volumeSlider);

    dockLayout->addLayout(leftBox, 3);
    dockLayout->addLayout(centerCol, 5);
    dockLayout->addLayout(rightBox, 3);
    outer->addWidget(dock);

    // Connexions UI & QMediaPlayer
    connect(m_playBtn, &QPushButton::clicked, this, &MediaPlayerWidget::onPlayPause);
    connect(m_stopBtn, &QPushButton::clicked, this, &MediaPlayerWidget::onStop);
    connect(m_prevBtn, &QPushButton::clicked, this, &MediaPlayerWidget::onPrevPreset);
    connect(m_nextBtn, &QPushButton::clicked, this, &MediaPlayerWidget::onNextPreset);
    connect(m_fileBtn, &QPushButton::clicked, this, &MediaPlayerWidget::onOpenFile);
    connect(m_urlBtn, &QPushButton::clicked, this, &MediaPlayerWidget::onOpenUrl);
    connect(m_videoBtn, &QPushButton::toggled, this, &MediaPlayerWidget::onToggleVideo);
    connect(m_muteBtn, &QPushButton::toggled, this, &MediaPlayerWidget::onMuteToggled);
    connect(m_volumeSlider, &QSlider::valueChanged, this, &MediaPlayerWidget::onVolumeChanged);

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
                m_subtitleLabel->setText(QStringLiteral("Erreur : %1").arg(m_player->errorString()));
            });

    refreshIcons();
}

void MediaPlayerWidget::setDarkTheme(bool dark)
{
    m_dark = dark;
    refreshIcons();
}

void MediaPlayerWidget::refreshIcons()
{
    const QColor fg = m_dark ? QColor(QStringLiteral("#E2E8F0")) : QColor(QStringLiteral("#18181B"));
    const QColor muted = m_dark ? QColor(QStringLiteral("#94A3B8")) : QColor(QStringLiteral("#52525B"));
    const QColor playFg = m_dark ? QColor(QStringLiteral("#042F2E")) : QColor(QStringLiteral("#FFFFFF"));
    const QColor artFg = m_dark ? QColor(QStringLiteral("#2DD4BF")) : QColor(QStringLiteral("#0F766E"));

    m_artIcon->setPixmap(UiIcons::icon(m_hasVideo ? UiIcons::Kind::Video : UiIcons::Kind::MusicNote,
                                       artFg, 22).pixmap(22, 22));
    m_prevBtn->setIcon(UiIcons::icon(UiIcons::Kind::Prev, muted, 15));
    m_nextBtn->setIcon(UiIcons::icon(UiIcons::Kind::Next, muted, 15));
    m_stopBtn->setIcon(UiIcons::icon(UiIcons::Kind::Stop, muted, 14));
    m_fileBtn->setIcon(UiIcons::icon(UiIcons::Kind::Folder, fg, 16));
    m_urlBtn->setIcon(UiIcons::icon(UiIcons::Kind::Globe, fg, 16));
    m_videoBtn->setIcon(UiIcons::icon(UiIcons::Kind::Video, fg, 16));

    const bool mutedState = m_muteBtn->isChecked() || m_player->volume() == 0;
    m_muteBtn->setIcon(UiIcons::icon(mutedState ? UiIcons::Kind::VolumeMuted : UiIcons::Kind::Volume, fg, 16));

    const bool playing = (m_player->state() == QMediaPlayer::PlayingState);
    m_playBtn->setIcon(UiIcons::icon(playing ? UiIcons::Kind::Pause : UiIcons::Kind::Play, playFg, 17));
}

void MediaPlayerWidget::onPlayPause()
{
    if (m_player->state() == QMediaPlayer::PlayingState) {
        m_player->pause();
    } else if (m_player->media().isNull()) {
        playPreset(m_currentPreset);
    } else {
        m_player->play();
    }
}

void MediaPlayerWidget::onStop()
{
    m_player->stop();
    m_hasVideo = false;
    m_videoBtn->setChecked(false);
    m_videoBtn->setEnabled(false);
    m_videoWidget->setVisible(false);
    m_subtitleLabel->setText(QStringLiteral("Arrêté"));
    m_elapsedLabel->setText(QStringLiteral("00:00"));
    refreshIcons();
    QTimer::singleShot(0, this, &MediaPlayerWidget::dockHeightChanged);
}

void MediaPlayerWidget::onPrevPreset()
{
    m_currentPreset = (m_currentPreset - 1 + m_presets.size()) % m_presets.size();
    playPreset(m_currentPreset);
}

void MediaPlayerWidget::onNextPreset()
{
    m_currentPreset = (m_currentPreset + 1) % m_presets.size();
    playPreset(m_currentPreset);
}

void MediaPlayerWidget::playPreset(int index)
{
    if (index < 0 || index >= m_presets.size()) {
        return;
    }
    m_currentPreset = index;
    const PresetStation &st = m_presets.at(index);
    playMedia(st.url, st.title, st.subtitle);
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
    playMedia(QUrl::fromLocalFile(path), QFileInfo(path).fileName(), QStringLiteral("Fichier local"));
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
    playMedia(url,
              url.host().isEmpty() ? urlStr.trimmed() : url.host(),
              QStringLiteral("Flux réseau personnalisé"));
}

void MediaPlayerWidget::playMedia(const QUrl &url, const QString &title, const QString &subtitle)
{
    m_titleLabel->setText(title);
    m_subtitleLabel->setText(subtitle);
    m_hasVideo = false;
    m_videoBtn->setChecked(false);
    m_videoBtn->setEnabled(false);
    m_videoWidget->setVisible(false);
    m_durationLabel->setText(QStringLiteral("LIVE"));
    m_seekSlider->setRange(0, 0);
    m_seekSlider->setEnabled(false);
    m_player->setMedia(QMediaContent(url));
    m_player->play();
    refreshIcons();
    QTimer::singleShot(0, this, &MediaPlayerWidget::dockHeightChanged);
}

void MediaPlayerWidget::onToggleVideo(bool checked)
{
    m_videoWidget->setVisible(checked && m_hasVideo);
    QTimer::singleShot(0, this, &MediaPlayerWidget::dockHeightChanged);
}

void MediaPlayerWidget::onStateChanged(QMediaPlayer::State state)
{
    Q_UNUSED(state)
    refreshIcons();
}

void MediaPlayerWidget::onMediaStatusChanged(QMediaPlayer::MediaStatus status)
{
    if (status == QMediaPlayer::BufferingMedia || status == QMediaPlayer::LoadingMedia) {
        m_durationLabel->setText(QStringLiteral("..."));
    } else if (status == QMediaPlayer::BufferedMedia && m_player->duration() <= 0) {
        m_durationLabel->setText(QStringLiteral("LIVE"));
    }
}

void MediaPlayerWidget::onPositionChanged(qint64 posMs)
{
    if (!m_seeking && m_seekSlider->maximum() > 0) {
        m_seekSlider->setValue(static_cast<int>(posMs));
    }
    m_elapsedLabel->setText(formatTimeMs(posMs));
    if (m_player->duration() <= 0 && m_player->state() == QMediaPlayer::PlayingState) {
        m_durationLabel->setText(QStringLiteral("LIVE"));
    }
}

void MediaPlayerWidget::onDurationChanged(qint64 durMs)
{
    const bool seekable = (durMs > 0);
    m_seekSlider->setEnabled(seekable);
    m_seekSlider->setRange(0, seekable ? static_cast<int>(durMs) : 0);
    m_durationLabel->setText(seekable ? formatTimeMs(durMs) : QStringLiteral("LIVE"));
}

void MediaPlayerWidget::onVideoAvailableChanged(bool available)
{
    m_hasVideo = available;
    m_videoBtn->setEnabled(available);
    m_videoBtn->setChecked(available);
    m_videoWidget->setVisible(available);
    refreshIcons();
    QTimer::singleShot(0, this, &MediaPlayerWidget::dockHeightChanged);
}

void MediaPlayerWidget::onMuteToggled(bool muted)
{
    m_player->setMuted(muted);
    refreshIcons();
}

void MediaPlayerWidget::onVolumeChanged(int value)
{
    m_player->setVolume(value);
    if (value == 0 || m_muteBtn->isChecked()) {
        refreshIcons();
    }
}
