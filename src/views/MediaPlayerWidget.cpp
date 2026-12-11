/**
 * @file MediaPlayerWidget.cpp
 * @brief Implémentation du lecteur audio/vidéo complet : WMF + QtMultimedia, playlist multi-fichiers,
 *        ±10 secondes, vitesse de lecture, relais radio et Picture-in-Picture.
 * @author Groupe 08
 */

#include "views/MediaPlayerWidget.h"

#include "services/SettingsService.h"
#include "views/UiIcons.h"
#include "views/VideoPipOverlay.h"
#include "views/WmfMediaBackend.h"

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMap>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSlider>
#include <QVBoxLayout>
#include <QVariant>
#include <QVideoWidget>

namespace {

const QString kKeyCustomStations = QStringLiteral("media_custom_stations");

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

QPushButton *makeTransportBtn(const QString &tooltip, QWidget *parent, int size = 30)
{
    auto *btn = new QPushButton(parent);
    btn->setProperty("mediaIcon", true);
    btn->setFixedSize(size, size);
    btn->setIconSize(QSize(15, 15));
    btn->setCursor(Qt::PointingHandCursor);
    btn->setToolTip(tooltip);
    return btn;
}

class RadioSettingsDialog : public QDialog
{
public:
    RadioSettingsDialog(const QList<RadioStation> &stations,
                        int currentStation,
                        QWidget *parent = nullptr)
        : QDialog(parent)
        , m_stations(stations)
    {
        setWindowTitle(QStringLiteral("Réglage des stations & relais radio"));
        setMinimumSize(640, 440);

        auto *root = new QVBoxLayout(this);
        auto *intro = new QLabel(
            QStringLiteral("Choisissez un relais à gauche, puis sélectionnez la station radio souhaitée."),
            this);
        intro->setProperty("muted", true);
        root->addWidget(intro);

        auto *listsRow = new QHBoxLayout();
        listsRow->setSpacing(12);

        m_relayList = new QListWidget(this);
        m_relayList->setMaximumWidth(210);
        m_stationList = new QListWidget(this);

        listsRow->addWidget(m_relayList, 1);
        listsRow->addWidget(m_stationList, 2);
        root->addLayout(listsRow, 1);

        auto *actionsRow = new QHBoxLayout();
        auto *listenBtn = new QPushButton(QStringLiteral("Écouter cette station"), this);
        listenBtn->setProperty("primary", true);
        m_deleteBtn = new QPushButton(QStringLiteral("Supprimer"), this);
        m_deleteBtn->setProperty("danger", true);
        m_deleteBtn->setEnabled(false);

        actionsRow->addWidget(listenBtn);
        actionsRow->addWidget(m_deleteBtn);
        actionsRow->addStretch();
        root->addLayout(actionsRow);

        auto *addBox = new QGroupBox(QStringLiteral("Ajouter une station ou un relais personnalisé"), this);
        auto *addLay = new QFormLayout(addBox);

        m_relayEdit = new QComboBox(addBox);
        m_relayEdit->setEditable(true);
        m_relayEdit->addItems({
            QStringLiteral("Relais Personnel"),
            QStringLiteral("Radio France"),
            QStringLiteral("SomaFM"),
            QStringLiteral("Radio Paradise")
        });

        m_nameEdit = new QLineEdit(addBox);
        m_nameEdit->setPlaceholderText(QStringLiteral("Ex. BBC World / Bloomberg..."));

        m_descEdit = new QLineEdit(addBox);
        m_descEdit->setPlaceholderText(QStringLiteral("Ex. Bourse & Marchés"));

        m_urlEdit = new QLineEdit(addBox);
        m_urlEdit->setPlaceholderText(QStringLiteral("https://.../flux.mp3"));

        auto *addBtn = new QPushButton(QStringLiteral("+ Ajouter au relais"), addBox);

        addLay->addRow(QStringLiteral("Relais :"), m_relayEdit);
        addLay->addRow(QStringLiteral("Nom de la station :"), m_nameEdit);
        addLay->addRow(QStringLiteral("Description :"), m_descEdit);
        addLay->addRow(QStringLiteral("URL du flux :"), m_urlEdit);
        addLay->addRow(QString(), addBtn);
        root->addWidget(addBox);

        auto *closeBox = new QDialogButtonBox(QDialogButtonBox::Close, this);
        root->addWidget(closeBox);

        connect(m_relayList, &QListWidget::currentTextChanged, this, [this]() { populateStations(); });
        connect(m_stationList, &QListWidget::currentRowChanged, this, [this]() {
            const int idx = selectedGlobalIndex();
            m_deleteBtn->setEnabled(idx >= 0 && idx < m_stations.size() && m_stations.at(idx).custom);
        });
        connect(m_stationList, &QListWidget::itemDoubleClicked, this, [this]() {
            m_chosenStation = selectedGlobalIndex();
            if (m_chosenStation >= 0) {
                accept();
            }
        });
        connect(listenBtn, &QPushButton::clicked, this, [this]() {
            m_chosenStation = selectedGlobalIndex();
            if (m_chosenStation < 0) {
                QMessageBox::information(this, QStringLiteral("Sélection"),
                                         QStringLiteral("Sélectionnez une station dans la liste."));
                return;
            }
            accept();
        });
        connect(addBtn, &QPushButton::clicked, this, [this]() {
            const QString name = m_nameEdit->text().trimmed();
            const QString relay = m_relayEdit->currentText().trimmed();
            const QUrl url(m_urlEdit->text().trimmed());
            if (name.isEmpty() || relay.isEmpty() || !url.isValid() || url.scheme().isEmpty()) {
                QMessageBox::warning(this, QStringLiteral("Champs requis"),
                                     QStringLiteral("Indiquez un nom, un relais et une URL valide (http/https)."));
                return;
            }
            RadioStation st;
            st.relay = relay;
            st.title = name;
            st.subtitle = m_descEdit->text().trimmed().isEmpty()
                              ? QStringLiteral("Relais personnalisé")
                              : m_descEdit->text().trimmed();
            st.url = url;
            st.custom = true;
            m_stations.append(st);
            m_addedStations.append(st);
            m_nameEdit->clear();
            m_descEdit->clear();
            m_urlEdit->clear();
            populateRelays(relay);
        });
        connect(m_deleteBtn, &QPushButton::clicked, this, [this]() {
            const int idx = selectedGlobalIndex();
            if (idx >= 0 && idx < m_stations.size() && m_stations.at(idx).custom) {
                m_removedUrls.append(m_stations.at(idx).url.toString());
                m_stations.removeAt(idx);
                populateRelays(m_relayList->currentItem() ? m_relayList->currentItem()->text() : QString());
            }
        });
        connect(closeBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

        QString initialRelay;
        if (currentStation >= 0 && currentStation < m_stations.size()) {
            initialRelay = m_stations.at(currentStation).relay;
        }
        populateRelays(initialRelay);
    }

    int chosenStationIndex() const { return m_chosenStation; }
    const QList<RadioStation> &addedStations() const { return m_addedStations; }
    const QStringList &removedUrls() const { return m_removedUrls; }

private:
    void populateRelays(const QString &selectRelay)
    {
        m_relayList->clear();
        m_relayList->addItem(QStringLiteral("Tous les relais"));
        QStringList relays;
        for (const RadioStation &st : m_stations) {
            if (!relays.contains(st.relay)) {
                relays.append(st.relay);
                m_relayList->addItem(st.relay);
            }
        }
        int rowToSelect = 0;
        if (!selectRelay.isEmpty()) {
            for (int i = 0; i < m_relayList->count(); ++i) {
                if (m_relayList->item(i)->text() == selectRelay) {
                    rowToSelect = i;
                    break;
                }
            }
        }
        m_relayList->setCurrentRow(rowToSelect);
        populateStations();
    }

    void populateStations()
    {
        m_stationList->clear();
        const QString relayFilter = m_relayList->currentItem()
                                        ? m_relayList->currentItem()->text()
                                        : QStringLiteral("Tous les relais");
        const bool allRelays = (relayFilter == QStringLiteral("Tous les relais"));

        for (int i = 0; i < m_stations.size(); ++i) {
            const RadioStation &st = m_stations.at(i);
            if (!allRelays && st.relay != relayFilter) {
                continue;
            }
            const QString label = QStringLiteral("%1  [%2]\n%3").arg(st.title, st.relay, st.subtitle);
            auto *item = new QListWidgetItem(label, m_stationList);
            item->setData(Qt::UserRole, i);
            item->setToolTip(st.url.toString());
        }
        if (m_stationList->count() > 0) {
            m_stationList->setCurrentRow(0);
        }
    }

    int selectedGlobalIndex() const
    {
        QListWidgetItem *item = m_stationList->currentItem();
        return item ? item->data(Qt::UserRole).toInt() : -1;
    }

    QList<RadioStation> m_stations;
    QList<RadioStation> m_addedStations;
    QStringList m_removedUrls;
    QListWidget *m_relayList = nullptr;
    QListWidget *m_stationList = nullptr;
    QPushButton *m_deleteBtn = nullptr;
    QComboBox *m_relayEdit = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    QLineEdit *m_descEdit = nullptr;
    QLineEdit *m_urlEdit = nullptr;
    int m_chosenStation = -1;
};

class PlaylistDialog : public QDialog
{
public:
    PlaylistDialog(QList<MediaTrack> &playlist,
                   int &currentTrack,
                   bool &loop,
                   bool &shuffle,
                   const std::function<void(int)> &playCallback,
                   const std::function<void()> &addFilesCallback,
                   QWidget *parent = nullptr)
        : QDialog(parent)
        , m_playlist(playlist)
        , m_currentTrack(currentTrack)
        , m_playCallback(playCallback)
    {
        setWindowTitle(QStringLiteral("File de lecture audio & vidéo"));
        setMinimumSize(540, 380);

        auto *root = new QVBoxLayout(this);

        auto *topRow = new QHBoxLayout();
        auto *addBtn = new QPushButton(QStringLiteral("+ Ajouter des fichiers..."), this);
        addBtn->setProperty("primary", true);
        auto *loopChk = new QCheckBox(QStringLiteral("Répéter la liste"), this);
        loopChk->setChecked(loop);
        auto *shuffleChk = new QCheckBox(QStringLiteral("Aléatoire"), this);
        shuffleChk->setChecked(shuffle);

        topRow->addWidget(addBtn);
        topRow->addStretch();
        topRow->addWidget(loopChk);
        topRow->addWidget(shuffleChk);

        m_list = new QListWidget(this);

        auto *btnRow = new QHBoxLayout();
        auto *playBtn = new QPushButton(QStringLiteral("Lire"), this);
        auto *upBtn = new QPushButton(QStringLiteral("Monter"), this);
        auto *downBtn = new QPushButton(QStringLiteral("Descendre"), this);
        auto *removeBtn = new QPushButton(QStringLiteral("Retirer"), this);
        auto *clearBtn = new QPushButton(QStringLiteral("Vider"), this);
        clearBtn->setProperty("danger", true);

        btnRow->addWidget(playBtn);
        btnRow->addWidget(upBtn);
        btnRow->addWidget(downBtn);
        btnRow->addWidget(removeBtn);
        btnRow->addStretch();
        btnRow->addWidget(clearBtn);

        auto *closeBox = new QDialogButtonBox(QDialogButtonBox::Close, this);

        root->addLayout(topRow);
        root->addWidget(m_list, 1);
        root->addLayout(btnRow);
        root->addWidget(closeBox);

        connect(loopChk, &QCheckBox::toggled, this, [&loop](bool v) { loop = v; });
        connect(shuffleChk, &QCheckBox::toggled, this, [&shuffle](bool v) { shuffle = v; });
        connect(addBtn, &QPushButton::clicked, this, [this, &addFilesCallback]() {
            addFilesCallback();
            refreshList();
        });
        connect(playBtn, &QPushButton::clicked, this, [this]() {
            const int r = m_list->currentRow();
            if (r >= 0 && r < m_playlist.size()) {
                m_playCallback(r);
                refreshList();
            }
        });
        connect(m_list, &QListWidget::itemDoubleClicked, this, [this]() {
            const int r = m_list->currentRow();
            if (r >= 0 && r < m_playlist.size()) {
                m_playCallback(r);
                refreshList();
            }
        });
        connect(upBtn, &QPushButton::clicked, this, [this]() {
            const int r = m_list->currentRow();
            if (r > 0 && r < m_playlist.size()) {
                m_playlist.swap(r, r - 1);
                if (m_currentTrack == r) {
                    m_currentTrack = r - 1;
                } else if (m_currentTrack == r - 1) {
                    m_currentTrack = r;
                }
                refreshList();
                m_list->setCurrentRow(r - 1);
            }
        });
        connect(downBtn, &QPushButton::clicked, this, [this]() {
            const int r = m_list->currentRow();
            if (r >= 0 && r + 1 < m_playlist.size()) {
                m_playlist.swap(r, r + 1);
                if (m_currentTrack == r) {
                    m_currentTrack = r + 1;
                } else if (m_currentTrack == r + 1) {
                    m_currentTrack = r;
                }
                refreshList();
                m_list->setCurrentRow(r + 1);
            }
        });
        connect(removeBtn, &QPushButton::clicked, this, [this]() {
            const int r = m_list->currentRow();
            if (r >= 0 && r < m_playlist.size()) {
                m_playlist.removeAt(r);
                if (m_currentTrack > r) {
                    --m_currentTrack;
                } else if (m_currentTrack == r) {
                    m_currentTrack = -1;
                }
                refreshList();
            }
        });
        connect(clearBtn, &QPushButton::clicked, this, [this]() {
            m_playlist.clear();
            m_currentTrack = -1;
            refreshList();
        });
        connect(closeBox, &QDialogButtonBox::rejected, this, &QDialog::accept);

        refreshList();
    }

private:
    void refreshList()
    {
        m_list->clear();
        for (int i = 0; i < m_playlist.size(); ++i) {
            const MediaTrack &t = m_playlist.at(i);
            const QString prefix = (i == m_currentTrack) ? QStringLiteral("▶ ") : QStringLiteral("   ");
            auto *item = new QListWidgetItem(
                QStringLiteral("%1%2. %3 (%4)").arg(prefix).arg(i + 1).arg(t.title, t.subtitle),
                m_list);
            item->setToolTip(t.url.toString());
        }
        if (m_currentTrack >= 0 && m_currentTrack < m_list->count()) {
            m_list->setCurrentRow(m_currentTrack);
        }
    }

    QList<MediaTrack> &m_playlist;
    int &m_currentTrack;
    std::function<void(int)> m_playCallback;
    QListWidget *m_list = nullptr;
};

} // namespace

MediaPlayerWidget::MediaPlayerWidget(QWidget *parent)
    : QWidget(parent)
    , m_player(new QMediaPlayer(this))
    , m_wmf(new WmfMediaBackend(this))
{
    setAcceptDrops(true);
    initDefaultStations();

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    // Option B : Barre "Edge Timeline" pleine largeur + Pilule Transport centree
    auto *dock = new QFrame(this);
    dock->setObjectName(QStringLiteral("mediaDock"));
    dock->setFixedHeight(70);

    auto *dockCol = new QVBoxLayout(dock);
    dockCol->setContentsMargins(0, 0, 0, 0);
    dockCol->setSpacing(0);

    // Piste de lecture tactile pleine largeur tout en haut
    m_seekSlider = new QSlider(Qt::Horizontal, dock);
    m_seekSlider->setObjectName(QStringLiteral("mediaSeekSlider"));
    m_seekSlider->setFixedHeight(8);
    m_seekSlider->setRange(0, 0);
    m_seekSlider->setEnabled(false);
    m_seekSlider->setCursor(Qt::PointingHandCursor);
    m_seekSlider->setToolTip(QStringLiteral("Cliquer ou glisser pour naviguer dans le média"));
    dockCol->addWidget(m_seekSlider);

    auto *dockLayout = new QHBoxLayout();
    dockLayout->setContentsMargins(16, 6, 16, 6);
    dockLayout->setSpacing(14);
    dockCol->addLayout(dockLayout, 1);

    // === 1. Zone gauche : Pochette + Titre / Temps + Sources ===
    auto *leftBox = new QHBoxLayout();
    leftBox->setSpacing(10);

    m_artBox = new QFrame(dock);
    m_artBox->setObjectName(QStringLiteral("mediaArt"));
    m_artBox->setFixedSize(40, 40);
    auto *artLay = new QHBoxLayout(m_artBox);
    artLay->setContentsMargins(0, 0, 0, 0);
    m_artIcon = new QLabel(m_artBox);
    m_artIcon->setAlignment(Qt::AlignCenter);
    m_artIcon->setStyleSheet(QStringLiteral("background: transparent; border: none;"));
    artLay->addWidget(m_artIcon);

    auto *metaCol = new QVBoxLayout();
    metaCol->setSpacing(2);
    metaCol->setContentsMargins(0, 1, 0, 1);

    m_titleLabel = new QLabel(m_stations.first().title, dock);
    m_titleLabel->setObjectName(QStringLiteral("mediaTitle"));
    m_titleLabel->setMinimumWidth(115);
    m_titleLabel->setMaximumWidth(210);

    auto *subRow = new QHBoxLayout();
    subRow->setContentsMargins(0, 0, 0, 0);
    subRow->setSpacing(6);

    m_elapsedLabel = new QLabel(QStringLiteral("00:00"), dock);
    m_elapsedLabel->setProperty("mediaTime", true);

    auto *slashLbl = new QLabel(QStringLiteral("/"), dock);
    slashLbl->setProperty("mediaTime", true);

    m_durationLabel = new QLabel(QStringLiteral("LIVE"), dock);
    m_durationLabel->setObjectName(QStringLiteral("mediaLiveBadge"));
    m_durationLabel->setAlignment(Qt::AlignCenter);

    m_subtitleLabel = new QLabel(
        QStringLiteral("%1 - Prêt").arg(m_stations.first().relay), dock);
    m_subtitleLabel->setObjectName(QStringLiteral("mediaSubtitle"));
    m_subtitleLabel->setMinimumWidth(75);
    m_subtitleLabel->setMaximumWidth(145);

    subRow->addWidget(m_elapsedLabel);
    subRow->addWidget(slashLbl);
    subRow->addWidget(m_durationLabel);
    subRow->addWidget(m_subtitleLabel, 1);

    metaCol->addWidget(m_titleLabel);
    metaCol->addLayout(subRow);

    m_sourceBtn = new QPushButton(QStringLiteral("Sources ▾"), dock);
    m_sourceBtn->setObjectName(QStringLiteral("mediaSourceBtn"));
    m_sourceBtn->setCursor(Qt::PointingHandCursor);
    m_sourceBtn->setToolTip(QStringLiteral("Choisir un relais, une station radio ou des fichiers"));
    m_sourceMenu = new QMenu(m_sourceBtn);
    m_sourceBtn->setMenu(m_sourceMenu);

    m_stationSettingsBtn = makeTransportBtn(QStringLiteral("Réglage des stations & relais radio"), dock, 28);

    leftBox->addWidget(m_artBox);
    leftBox->addLayout(metaCol);
    leftBox->addWidget(m_sourceBtn);
    leftBox->addWidget(m_stationSettingsBtn);

    // === 2. Zone centrale : Pilule Transport symétrique ===
    auto *transportPill = new QFrame(dock);
    transportPill->setObjectName(QStringLiteral("mediaTransportPill"));
    transportPill->setFixedHeight(44);
    auto *transportRow = new QHBoxLayout(transportPill);
    transportRow->setContentsMargins(8, 4, 8, 4);
    transportRow->setSpacing(4);

    m_prevBtn = makeTransportBtn(QStringLiteral("Piste ou station précédente"), transportPill, 28);
    m_rewindBtn = makeTransportBtn(QStringLiteral("Reculer de 10 secondes"), transportPill, 28);

    m_playBtn = new QPushButton(transportPill);
    m_playBtn->setObjectName(QStringLiteral("mediaPlayBtn"));
    m_playBtn->setFixedSize(36, 36);
    m_playBtn->setIconSize(QSize(15, 15));
    m_playBtn->setCursor(Qt::PointingHandCursor);
    m_playBtn->setToolTip(QStringLiteral("Lecture / Pause"));

    m_forwardBtn = makeTransportBtn(QStringLiteral("Avancer de 10 secondes"), transportPill, 28);
    m_nextBtn = makeTransportBtn(QStringLiteral("Piste ou station suivante"), transportPill, 28);
    m_stopBtn = makeTransportBtn(QStringLiteral("Arrêter"), transportPill, 28);

    m_speedBtn = new QPushButton(QStringLiteral("1x"), transportPill);
    m_speedBtn->setProperty("mediaIcon", true);
    m_speedBtn->setFixedSize(38, 26);
    m_speedBtn->setCursor(Qt::PointingHandCursor);
    m_speedBtn->setToolTip(QStringLiteral("Vitesse de lecture (0.5x -> 2x)"));

    transportRow->addWidget(m_prevBtn);
    transportRow->addWidget(m_rewindBtn);
    transportRow->addWidget(m_playBtn);
    transportRow->addWidget(m_forwardBtn);
    transportRow->addWidget(m_nextBtn);
    transportRow->addWidget(m_stopBtn);
    transportRow->addWidget(m_speedBtn);

    // === 3. Zone droite : Multi-fichiers / URL / File / PiP / Volume ===
    auto *rightBox = new QHBoxLayout();
    rightBox->setSpacing(6);

    m_fileBtn = new QPushButton(QStringLiteral("+ Fichiers"), dock);
    m_fileBtn->setProperty("mediaPill", true);
    m_fileBtn->setFixedHeight(28);
    m_fileBtn->setIconSize(QSize(14, 14));
    m_fileBtn->setCursor(Qt::PointingHandCursor);
    m_fileBtn->setToolTip(QStringLiteral("Ouvrir un ou plusieurs fichiers audio/vidéo (MP4, MKV, WEBM, MP3...)"));

    m_urlBtn = makeTransportBtn(QStringLiteral("Ouvrir un flux audio ou vidéo par URL"), dock, 28);

    m_playlistBtn = new QPushButton(QStringLiteral("File (0)"), dock);
    m_playlistBtn->setProperty("mediaPill", true);
    m_playlistBtn->setFixedHeight(28);
    m_playlistBtn->setIconSize(QSize(14, 14));
    m_playlistBtn->setCursor(Qt::PointingHandCursor);
    m_playlistBtn->setToolTip(QStringLiteral("Ouvrir la file de lecture multi-fichiers"));

    m_videoBtn = new QPushButton(QStringLiteral("PiP"), dock);
    m_videoBtn->setProperty("mediaPill", true);
    m_videoBtn->setFixedHeight(28);
    m_videoBtn->setIconSize(QSize(14, 14));
    m_videoBtn->setCursor(Qt::PointingHandCursor);
    m_videoBtn->setToolTip(QStringLiteral("Afficher / masquer la vidéo en fenêtre détachable (PiP)"));
    m_videoBtn->setCheckable(true);
    m_videoBtn->setEnabled(false);

    auto *rightSep = new QFrame(dock);
    rightSep->setFixedSize(1, 22);
    rightSep->setObjectName(QStringLiteral("mediaRightSep"));

    m_muteBtn = makeTransportBtn(QStringLiteral("Couper / rétablir le son"), dock, 28);
    m_muteBtn->setCheckable(true);

    m_volumeSlider = new QSlider(Qt::Horizontal, dock);
    m_volumeSlider->setObjectName(QStringLiteral("mediaVolumeSlider"));
    m_volumeSlider->setRange(0, 100);
    m_volumeSlider->setValue(70);
    m_volumeSlider->setFixedWidth(70);
    m_player->setVolume(70);
    m_wmf->setVolume(70);

    rightBox->addStretch();
    rightBox->addWidget(m_fileBtn);
    rightBox->addWidget(m_urlBtn);
    rightBox->addWidget(m_playlistBtn);
    rightBox->addWidget(m_videoBtn);
    rightBox->addWidget(rightSep);
    rightBox->addWidget(m_muteBtn);
    rightBox->addWidget(m_volumeSlider);

    dockLayout->addLayout(leftBox, 1);
    dockLayout->addWidget(transportPill, 0, Qt::AlignCenter);
    dockLayout->addLayout(rightBox, 1);
    outer->addWidget(dock);

    rebuildSourceMenu();

    // Connexions contrôles UI
    connect(m_stationSettingsBtn, &QPushButton::clicked, this, &MediaPlayerWidget::openStationSettings);
    connect(m_playBtn, &QPushButton::clicked, this, &MediaPlayerWidget::onPlayPause);
    connect(m_stopBtn, &QPushButton::clicked, this, &MediaPlayerWidget::onStop);
    connect(m_prevBtn, &QPushButton::clicked, this, &MediaPlayerWidget::onPrevItem);
    connect(m_nextBtn, &QPushButton::clicked, this, &MediaPlayerWidget::onNextItem);
    connect(m_rewindBtn, &QPushButton::clicked, this, &MediaPlayerWidget::onRewind10s);
    connect(m_forwardBtn, &QPushButton::clicked, this, &MediaPlayerWidget::onForward10s);
    connect(m_speedBtn, &QPushButton::clicked, this, &MediaPlayerWidget::onCycleSpeed);
    connect(m_fileBtn, &QPushButton::clicked, this, [this]() { onOpenFiles(true); });
    connect(m_urlBtn, &QPushButton::clicked, this, &MediaPlayerWidget::onOpenUrl);
    connect(m_playlistBtn, &QPushButton::clicked, this, &MediaPlayerWidget::openPlaylistDialog);
    connect(m_videoBtn, &QPushButton::toggled, this, &MediaPlayerWidget::onToggleVideo);
    connect(m_muteBtn, &QPushButton::toggled, this, &MediaPlayerWidget::onMuteToggled);
    connect(m_volumeSlider, &QSlider::valueChanged, this, &MediaPlayerWidget::onVolumeChanged);

    connect(m_seekSlider, &QSlider::sliderPressed, this, [this]() { m_seeking = true; });
    connect(m_seekSlider, &QSlider::sliderReleased, this, [this]() {
        m_seeking = false;
        const qint64 pos = m_seekSlider->value();
        if (usingWmf()) {
            m_wmf->seekMs(pos);
        } else {
            m_player->setPosition(pos);
        }
    });

    // Connexions backend QtMultimedia (radios HTTP + repli / Linux)
    connect(m_player, &QMediaPlayer::stateChanged, this, &MediaPlayerWidget::onQtStateChanged);
    connect(m_player, &QMediaPlayer::mediaStatusChanged, this, &MediaPlayerWidget::onQtMediaStatusChanged);
    connect(m_player, &QMediaPlayer::positionChanged, this, &MediaPlayerWidget::onPositionChanged);
    connect(m_player, &QMediaPlayer::durationChanged, this, &MediaPlayerWidget::onDurationChanged);
    connect(m_player, &QMediaPlayer::videoAvailableChanged,
            this, &MediaPlayerWidget::onVideoAvailableChanged);
    connect(m_player, qOverload<QMediaPlayer::Error>(&QMediaPlayer::error),
            this, [this](QMediaPlayer::Error) {
                if (!usingWmf()) {
                    m_subtitleLabel->setText(QStringLiteral("Erreur : %1").arg(m_player->errorString()));
                }
            });

    // Connexions backend WMF natif Windows (vidéos & audios locaux sans erreur DirectShow)
    connect(m_wmf, &WmfMediaBackend::frameReady, this, [this](const QImage &frame) {
        if (m_videoPip != nullptr) {
            m_videoPip->setFrame(frame);
        }
    });
    connect(m_wmf, &WmfMediaBackend::positionChanged, this, &MediaPlayerWidget::onPositionChanged);
    connect(m_wmf, &WmfMediaBackend::durationChanged, this, &MediaPlayerWidget::onDurationChanged);
    connect(m_wmf, &WmfMediaBackend::videoAvailableChanged, this, &MediaPlayerWidget::onVideoAvailableChanged);
    connect(m_wmf, &WmfMediaBackend::stateChanged, this, [this](bool playing) {
        refreshIcons();
        if (m_videoPip != nullptr) {
            m_videoPip->setPlayingState(playing);
        }
    });
    connect(m_wmf, &WmfMediaBackend::endOfMedia, this, &MediaPlayerWidget::handleMediaEnded);
    connect(m_wmf, &WmfMediaBackend::errorOccurred, this, [this](const QString &msg) {
        // En cas de format exotique non supporté par WMF, tente un repli QtMultimedia
        if (m_currentTrack >= 0 && m_currentTrack < m_playlist.size()) {
            const MediaTrack &t = m_playlist.at(m_currentTrack);
            if (m_videoPip != nullptr) {
                m_videoPip->showNativeVideoSurface();
            }
            m_player->setPlaybackRate(m_playbackRate);
            m_player->setMedia(QMediaContent(t.url));
            m_player->play();
            return;
        }
        m_subtitleLabel->setText(msg);
    });

    updatePlaylistBadge();
    refreshIcons();
}

void MediaPlayerWidget::initDefaultStations()
{
    m_stations = {
        {QStringLiteral("Radio France"), QStringLiteral("France Info"),
         QStringLiteral("Actualités & Économie (En direct)"),
         QUrl(QStringLiteral("https://icecast.radiofrance.fr/franceinfo-midfi.mp3")), false},
        {QStringLiteral("Radio France"), QStringLiteral("France Inter"),
         QStringLiteral("Généraliste & Débats (En direct)"),
         QUrl(QStringLiteral("https://icecast.radiofrance.fr/franceinter-midfi.mp3")), false},
        {QStringLiteral("Radio France"), QStringLiteral("France Culture"),
         QStringLiteral("Économie & Savoirs (En direct)"),
         QUrl(QStringLiteral("https://icecast.radiofrance.fr/franceculture-midfi.mp3")), false},
        {QStringLiteral("Radio France"), QStringLiteral("FIP"),
         QStringLiteral("Musique éclectique sans pub"),
         QUrl(QStringLiteral("https://icecast.radiofrance.fr/fip-midfi.mp3")), false},
        {QStringLiteral("SomaFM"), QStringLiteral("Groove Salad"),
         QStringLiteral("Musique Focus (Ambient / Downtempo)"),
         QUrl(QStringLiteral("https://ice1.somafm.com/groovesalad-128-mp3")), false},
        {QStringLiteral("SomaFM"), QStringLiteral("Lush"),
         QStringLiteral("Ambiance calme (Voix & Électro)"),
         QUrl(QStringLiteral("https://ice1.somafm.com/lush-128-mp3")), false},
        {QStringLiteral("SomaFM"), QStringLiteral("DEF CON Radio"),
         QStringLiteral("Électro & Rythme Tech"),
         QUrl(QStringLiteral("https://ice1.somafm.com/defcon-128-mp3")), false},
        {QStringLiteral("Radio Paradise"), QStringLiteral("Main Mix"),
         QStringLiteral("Mix Musical International 128k"),
         QUrl(QStringLiteral("https://stream.radioparadise.com/mp3-128")), false},
        {QStringLiteral("Radio Paradise"), QStringLiteral("Mellow Mix"),
         QStringLiteral("Acoustique & Détente"),
         QUrl(QStringLiteral("https://stream.radioparadise.com/mellow-128")), false}
    };
}

void MediaPlayerWidget::setSettingsService(SettingsService *settings)
{
    m_settings = settings;
    loadCustomStations();
    rebuildSourceMenu();
}

void MediaPlayerWidget::setVideoPipOverlay(VideoPipOverlay *pipOverlay)
{
    m_videoPip = pipOverlay;
    if (m_videoPip != nullptr) {
        m_player->setVideoOutput(m_videoPip->videoWidget());
        connect(m_videoPip, &VideoPipOverlay::closedByUser, this, [this]() {
            m_videoBtn->blockSignals(true);
            m_videoBtn->setChecked(false);
            m_videoBtn->blockSignals(false);
        });
        connect(m_videoPip, &VideoPipOverlay::rewindRequested, this, &MediaPlayerWidget::onRewind10s);
        connect(m_videoPip, &VideoPipOverlay::playPauseRequested, this, &MediaPlayerWidget::onPlayPause);
        connect(m_videoPip, &VideoPipOverlay::forwardRequested, this, &MediaPlayerWidget::onForward10s);
    }
}

void MediaPlayerWidget::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void MediaPlayerWidget::dropEvent(QDropEvent *event)
{
    QStringList paths;
    for (const QUrl &u : event->mimeData()->urls()) {
        if (u.isLocalFile()) {
            paths.append(u.toLocalFile());
        }
    }
    if (!paths.isEmpty()) {
        enqueueFiles(paths, false);
        event->acceptProposedAction();
    }
}

void MediaPlayerWidget::loadCustomStations()
{
    if (m_settings == nullptr) {
        return;
    }
    const QString raw = m_settings->value(kKeyCustomStations);
    if (raw.isEmpty()) {
        return;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(raw.toUtf8());
    if (!doc.isArray()) {
        return;
    }
    for (const QJsonValue &v : doc.array()) {
        const QJsonObject o = v.toObject();
        const QUrl url(o.value(QStringLiteral("url")).toString());
        const QString title = o.value(QStringLiteral("title")).toString().trimmed();
        if (!title.isEmpty() && url.isValid()) {
            RadioStation st;
            st.relay = o.value(QStringLiteral("relay")).toString(QStringLiteral("Relais Personnel"));
            st.title = title;
            st.subtitle = o.value(QStringLiteral("subtitle")).toString(QStringLiteral("Station personnalisée"));
            st.url = url;
            st.custom = true;
            m_stations.append(st);
        }
    }
}

void MediaPlayerWidget::saveCustomStations() const
{
    if (m_settings == nullptr) {
        return;
    }
    QJsonArray arr;
    for (const RadioStation &st : m_stations) {
        if (!st.custom) {
            continue;
        }
        QJsonObject o;
        o.insert(QStringLiteral("relay"), st.relay);
        o.insert(QStringLiteral("title"), st.title);
        o.insert(QStringLiteral("subtitle"), st.subtitle);
        o.insert(QStringLiteral("url"), st.url.toString());
        arr.append(o);
    }
    m_settings->setValue(kKeyCustomStations,
                         QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact)));
}

void MediaPlayerWidget::rebuildSourceMenu()
{
    m_sourceMenu->clear();

    QMap<QString, QMenu *> relayMenus;
    for (int i = 0; i < m_stations.size(); ++i) {
        const RadioStation &st = m_stations.at(i);
        QMenu *sub = relayMenus.value(st.relay, nullptr);
        if (sub == nullptr) {
            sub = m_sourceMenu->addMenu(st.relay);
            relayMenus.insert(st.relay, sub);
        }
        QAction *act = sub->addAction(QStringLiteral("%1 (%2)").arg(st.title, st.subtitle));
        connect(act, &QAction::triggered, this, [this, i]() { playStation(i); });
    }

    m_sourceMenu->addSeparator();
    QAction *cfgAct = m_sourceMenu->addAction(QStringLiteral("Réglage des stations & relais..."));
    connect(cfgAct, &QAction::triggered, this, &MediaPlayerWidget::openStationSettings);

    QAction *multiAct = m_sourceMenu->addAction(QStringLiteral("Ouvrir plusieurs vidéos / audios..."));
    connect(multiAct, &QAction::triggered, this, [this]() { onOpenFiles(true); });

    QAction *appendAct = m_sourceMenu->addAction(QStringLiteral("Ajouter des fichiers à la file..."));
    connect(appendAct, &QAction::triggered, this, [this]() { onOpenFiles(false); });

    QAction *queueAct = m_sourceMenu->addAction(QStringLiteral("Voir la file de lecture..."));
    connect(queueAct, &QAction::triggered, this, &MediaPlayerWidget::openPlaylistDialog);
}

void MediaPlayerWidget::updatePlaylistBadge()
{
    m_playlistBtn->setText(QStringLiteral("File (%1)").arg(m_playlist.size()));
}

const QList<RadioStation> &MediaPlayerWidget::stations() const
{
    return m_stations;
}

void MediaPlayerWidget::addCustomStation(const RadioStation &station)
{
    RadioStation s = station;
    s.custom = true;
    m_stations.append(s);
    saveCustomStations();
    rebuildSourceMenu();
}

void MediaPlayerWidget::removeCustomStation(int index)
{
    if (index >= 0 && index < m_stations.size() && m_stations.at(index).custom) {
        m_stations.removeAt(index);
        saveCustomStations();
        rebuildSourceMenu();
    }
}

void MediaPlayerWidget::openStationSettings()
{
    RadioSettingsDialog dlg(m_stations, m_currentStation, this);
    if (dlg.exec() == QDialog::Accepted || !dlg.addedStations().isEmpty() || !dlg.removedUrls().isEmpty()) {
        for (const QString &url : dlg.removedUrls()) {
            for (int i = m_stations.size() - 1; i >= 0; --i) {
                if (m_stations.at(i).custom && m_stations.at(i).url.toString() == url) {
                    m_stations.removeAt(i);
                }
            }
        }
        for (const RadioStation &st : dlg.addedStations()) {
            m_stations.append(st);
        }
        saveCustomStations();
        rebuildSourceMenu();

        if (dlg.chosenStationIndex() >= 0 && dlg.chosenStationIndex() < m_stations.size()) {
            playStation(dlg.chosenStationIndex());
        }
    }
}

void MediaPlayerWidget::openPlaylistDialog()
{
    PlaylistDialog dlg(
        m_playlist,
        m_currentTrack,
        m_loopPlaylist,
        m_shufflePlaylist,
        [this](int idx) { playPlaylistIndex(idx); },
        [this]() { onOpenFiles(false); },
        this);
    dlg.exec();
    updatePlaylistBadge();
}

void MediaPlayerWidget::setDarkTheme(bool dark)
{
    m_dark = dark;
    refreshIcons();
    if (m_videoPip != nullptr) {
        m_videoPip->setDarkTheme(dark);
    }
}

bool MediaPlayerWidget::usingWmf() const
{
    return m_wmf != nullptr && m_wmf->isActive();
}

bool MediaPlayerWidget::isCurrentlyPlaying() const
{
    return usingWmf() ? m_wmf->isPlaying() : (m_player->state() == QMediaPlayer::PlayingState);
}

void MediaPlayerWidget::refreshIcons()
{
    const QColor fg = m_dark ? QColor(QStringLiteral("#F3F5EE")) : QColor(QStringLiteral("#11130C"));
    const QColor muted = m_dark ? QColor(QStringLiteral("#8E9582")) : QColor(QStringLiteral("#666C5B"));
    const QColor playFg = m_dark ? QColor(QStringLiteral("#0C0F02")) : QColor(QStringLiteral("#FFFFFF"));
    const QColor artFg = m_hasVideo
                             ? QColor(QStringLiteral("#0E1102"))
                             : (m_dark ? QColor(QStringLiteral("#E2FA3A")) : QColor(QStringLiteral("#11130C")));

    if (m_artBox != nullptr) {
        m_artBox->setStyleSheet(
            m_hasVideo ? QStringLiteral("background-color: %1; border-color: %1;")
                             .arg(m_dark ? QStringLiteral("#E2FA3A") : QStringLiteral("#D4F026"))
                       : QString());
    }

    m_artIcon->setPixmap(UiIcons::icon(m_hasVideo ? UiIcons::Kind::Video : UiIcons::Kind::MusicNote,
                                       artFg, 20).pixmap(20, 20));
    m_stationSettingsBtn->setIcon(UiIcons::icon(UiIcons::Kind::Settings, muted, 14));
    m_prevBtn->setIcon(UiIcons::icon(UiIcons::Kind::Prev, muted, 13));
    m_rewindBtn->setIcon(UiIcons::icon(UiIcons::Kind::Rewind10, fg, 14));
    m_forwardBtn->setIcon(UiIcons::icon(UiIcons::Kind::Forward10, fg, 14));
    m_nextBtn->setIcon(UiIcons::icon(UiIcons::Kind::Next, muted, 13));
    m_stopBtn->setIcon(UiIcons::icon(UiIcons::Kind::Stop, muted, 12));
    m_fileBtn->setIcon(UiIcons::icon(UiIcons::Kind::Folder, fg, 14));
    m_urlBtn->setIcon(UiIcons::icon(UiIcons::Kind::Globe, fg, 14));
    m_playlistBtn->setIcon(UiIcons::icon(UiIcons::Kind::Playlist, fg, 13));
    m_videoBtn->setIcon(UiIcons::icon(UiIcons::Kind::Video, fg, 14));

    const bool mutedState = m_muteBtn->isChecked() || m_volumeSlider->value() == 0;
    m_muteBtn->setIcon(UiIcons::icon(mutedState ? UiIcons::Kind::VolumeMuted : UiIcons::Kind::Volume, fg, 15));

    const bool playing = isCurrentlyPlaying();
    m_playBtn->setIcon(UiIcons::icon(playing ? UiIcons::Kind::Pause : UiIcons::Kind::Play, playFg, 16));
}

void MediaPlayerWidget::onPlayPause()
{
    if (usingWmf()) {
        if (m_wmf->isPlaying()) {
            m_wmf->pause();
        } else {
            m_wmf->play();
        }
        return;
    }

    if (m_player->state() == QMediaPlayer::PlayingState) {
        m_player->pause();
    } else if (m_player->media().isNull()) {
        if (!m_playlist.isEmpty() && !m_radioMode) {
            playPlaylistIndex(qMax(0, m_currentTrack));
        } else {
            playStation(m_currentStation);
        }
    } else {
        m_player->play();
    }
}

void MediaPlayerWidget::stopActiveBackends()
{
    m_wmf->stop();
    m_player->stop();
}

void MediaPlayerWidget::onStop()
{
    stopActiveBackends();
    m_hasVideo = false;
    m_videoBtn->setChecked(false);
    m_videoBtn->setEnabled(false);
    if (m_videoPip != nullptr) {
        m_videoPip->clearFrame();
        m_videoPip->setVisible(false);
    }
    m_subtitleLabel->setText(QStringLiteral("Arrêté"));
    m_elapsedLabel->setText(QStringLiteral("00:00"));
    refreshIcons();
}

void MediaPlayerWidget::onRewind10s()
{
    if (usingWmf()) {
        m_wmf->seekMs(qMax<qint64>(0, m_wmf->positionMs() - 10000));
    } else if (m_player->isSeekable() || m_player->duration() > 0) {
        m_player->setPosition(qMax<qint64>(0, m_player->position() - 10000));
    }
}

void MediaPlayerWidget::onForward10s()
{
    if (usingWmf()) {
        const qint64 dur = m_wmf->durationMs();
        const qint64 target = m_wmf->positionMs() + 10000;
        m_wmf->seekMs(dur > 0 ? qMin(dur, target) : target);
    } else if (m_player->isSeekable() || m_player->duration() > 0) {
        const qint64 dur = m_player->duration();
        const qint64 target = m_player->position() + 10000;
        m_player->setPosition(dur > 0 ? qMin(dur, target) : target);
    }
}

void MediaPlayerWidget::onCycleSpeed()
{
    static const double kRates[] = {0.5, 1.0, 1.25, 1.5, 2.0};
    int nextIdx = 1;
    for (int i = 0; i < 5; ++i) {
        if (qAbs(m_playbackRate - kRates[i]) < 0.05) {
            nextIdx = (i + 1) % 5;
            break;
        }
    }
    m_playbackRate = kRates[nextIdx];
    m_speedBtn->setText(QStringLiteral("%1x").arg(m_playbackRate, 0, 'g', 3));
    m_wmf->setPlaybackRate(m_playbackRate);
    m_player->setPlaybackRate(m_playbackRate);
}

void MediaPlayerWidget::onPrevItem()
{
    if (!m_radioMode && !m_playlist.isEmpty()) {
        const int idx = (m_currentTrack - 1 + m_playlist.size()) % m_playlist.size();
        playPlaylistIndex(idx);
        return;
    }
    if (!m_stations.isEmpty()) {
        m_currentStation = (m_currentStation - 1 + m_stations.size()) % m_stations.size();
        playStation(m_currentStation);
    }
}

void MediaPlayerWidget::onNextItem()
{
    if (!m_radioMode && !m_playlist.isEmpty()) {
        int nextIdx = 0;
        if (m_shufflePlaylist && m_playlist.size() > 1) {
            nextIdx = QRandomGenerator::global()->bounded(m_playlist.size());
        } else {
            nextIdx = (m_currentTrack + 1) % m_playlist.size();
        }
        playPlaylistIndex(nextIdx);
        return;
    }
    if (!m_stations.isEmpty()) {
        m_currentStation = (m_currentStation + 1) % m_stations.size();
        playStation(m_currentStation);
    }
}

void MediaPlayerWidget::handleMediaEnded()
{
    if (m_radioMode || m_playlist.isEmpty()) {
        return;
    }
    if (m_shufflePlaylist && m_playlist.size() > 1) {
        playPlaylistIndex(QRandomGenerator::global()->bounded(m_playlist.size()));
        return;
    }
    const int nextIdx = m_currentTrack + 1;
    if (nextIdx < m_playlist.size()) {
        playPlaylistIndex(nextIdx);
    } else if (m_loopPlaylist) {
        playPlaylistIndex(0);
    }
}

void MediaPlayerWidget::playStation(int index)
{
    if (index < 0 || index >= m_stations.size()) {
        return;
    }
    m_radioMode = true;
    m_currentStation = index;
    const RadioStation &st = m_stations.at(index);
    playMedia(st.url, st.title, QStringLiteral("%1 : %2").arg(st.relay, st.subtitle));
}

void MediaPlayerWidget::enqueueFiles(const QStringList &paths, bool replaceQueue)
{
    if (paths.isEmpty()) {
        return;
    }
    const int startAt = replaceQueue ? 0 : m_playlist.size();
    if (replaceQueue) {
        m_playlist.clear();
        m_currentTrack = -1;
    }
    for (const QString &p : paths) {
        MediaTrack t;
        t.url = QUrl::fromLocalFile(p);
        t.title = QFileInfo(p).fileName();
        t.subtitle = QStringLiteral("Fichier local");
        t.isLocalFile = true;
        m_playlist.append(t);
    }
    updatePlaylistBadge();
    if (replaceQueue || !isCurrentlyPlaying()) {
        playPlaylistIndex(startAt);
    }
}

void MediaPlayerWidget::playPlaylistIndex(int index)
{
    if (index < 0 || index >= m_playlist.size()) {
        return;
    }
    m_radioMode = false;
    m_currentTrack = index;
    const MediaTrack &t = m_playlist.at(index);
    const QString counter = m_playlist.size() > 1
                                ? QStringLiteral("Piste %1/%2 (%3)").arg(index + 1).arg(m_playlist.size()).arg(t.subtitle)
                                : t.subtitle;
    playMedia(t.url, t.title, counter);
}

void MediaPlayerWidget::onOpenFiles(bool replaceQueue)
{
    const QString startDir = m_settings != nullptr ? m_settings->lastDirectory() : QString();
    const QStringList paths = QFileDialog::getOpenFileNames(
        this,
        QStringLiteral("Ouvrir des vidéos (YouTube, cours) ou fichiers audio"),
        startDir,
        QStringLiteral("Médias (*.mp4 *.mkv *.webm *.avi *.mov *.wmv *.mp3 *.wav *.ogg *.m4a *.flac);;Tous (*.*)"));
    if (paths.isEmpty()) {
        return;
    }
    if (m_settings != nullptr) {
        m_settings->setLastDirectory(QFileInfo(paths.first()).absolutePath());
    }
    enqueueFiles(paths, replaceQueue);
}

void MediaPlayerWidget::onOpenUrl()
{
    bool ok = false;
    const QString urlStr = QInputDialog::getText(
        this,
        QStringLiteral("Ouvrir un flux audio ou vidéo"),
        QStringLiteral("URL du flux (radio MP3/AAC ou vidéo directe) :"),
        QLineEdit::Normal,
        QString(),
        &ok);
    if (!ok || urlStr.trimmed().isEmpty()) {
        return;
    }
    MediaTrack t;
    t.url = QUrl(urlStr.trimmed());
    t.title = t.url.host().isEmpty() ? urlStr.trimmed() : t.url.host();
    t.subtitle = QStringLiteral("Flux réseau");
    t.isLocalFile = false;
    m_playlist.append(t);
    updatePlaylistBadge();
    playPlaylistIndex(m_playlist.size() - 1);
}

void MediaPlayerWidget::playMedia(const QUrl &url, const QString &title, const QString &subtitle)
{
    stopActiveBackends();

    m_activeTitle = title;
    m_titleLabel->setText(title);
    m_subtitleLabel->setText(subtitle);
    m_hasVideo = false;
    m_videoBtn->setChecked(false);
    m_videoBtn->setEnabled(false);
    m_durationLabel->setText(QStringLiteral("LIVE"));
    m_elapsedLabel->setText(QStringLiteral("00:00"));
    m_seekSlider->setRange(0, 0);
    m_seekSlider->setEnabled(false);

    if (m_videoPip != nullptr) {
        m_videoPip->clearFrame();
        m_videoPip->setVisible(false);
        m_videoPip->setTitle(title);
        m_videoPip->setProgress(0, 0);
    }

    // Sur Windows, les fichiers locaux passent par Windows Media Foundation (WMF)
    // pour lire H.264/MP4/HEVC/AAC sans erreur DirectShow.
    if (url.isLocalFile() && WmfMediaBackend::isAvailable()) {
        m_wmf->setPlaybackRate(m_playbackRate);
        m_wmf->setVolume(m_volumeSlider->value());
        m_wmf->setMuted(m_muteBtn->isChecked());
        if (m_wmf->openFile(url.toLocalFile())) {
            refreshIcons();
            return;
        }
    }

    if (m_videoPip != nullptr) {
        m_videoPip->showNativeVideoSurface();
    }
    m_player->setPlaybackRate(m_playbackRate);
    m_player->setMedia(QMediaContent(url));
    m_player->play();
    refreshIcons();
}

void MediaPlayerWidget::onToggleVideo(bool checked)
{
    if (m_videoPip != nullptr && m_hasVideo) {
        m_videoPip->setVisible(checked);
        if (checked) {
            m_videoPip->repositionInParent();
        }
    }
}

void MediaPlayerWidget::onQtStateChanged(QMediaPlayer::State state)
{
    if (!usingWmf()) {
        refreshIcons();
        if (m_videoPip != nullptr) {
            m_videoPip->setPlayingState(state == QMediaPlayer::PlayingState);
        }
    }
}

void MediaPlayerWidget::onQtMediaStatusChanged(QMediaPlayer::MediaStatus status)
{
    if (usingWmf()) {
        return;
    }
    if (status == QMediaPlayer::BufferingMedia || status == QMediaPlayer::LoadingMedia) {
        m_durationLabel->setText(QStringLiteral("..."));
    } else if (status == QMediaPlayer::BufferedMedia && m_player->duration() <= 0) {
        m_durationLabel->setText(QStringLiteral("LIVE"));
    } else if (status == QMediaPlayer::EndOfMedia) {
        handleMediaEnded();
    }
}

void MediaPlayerWidget::onPositionChanged(qint64 posMs)
{
    if (!m_seeking && m_seekSlider->maximum() > 0) {
        m_seekSlider->setValue(static_cast<int>(posMs));
    }
    m_elapsedLabel->setText(formatTimeMs(posMs));
    const qint64 dur = usingWmf() ? m_wmf->durationMs() : m_player->duration();
    if (m_videoPip != nullptr) {
        m_videoPip->setProgress(posMs, dur);
    }
    if (dur <= 0 && isCurrentlyPlaying()) {
        m_durationLabel->setText(QStringLiteral("LIVE"));
    }
}

void MediaPlayerWidget::onDurationChanged(qint64 durMs)
{
    const bool seekable = (durMs > 0);
    m_seekSlider->setEnabled(seekable);
    m_seekSlider->setRange(0, seekable ? static_cast<int>(durMs) : 0);
    m_durationLabel->setText(seekable ? formatTimeMs(durMs) : QStringLiteral("LIVE"));
    if (m_videoPip != nullptr) {
        m_videoPip->setProgress(seekable ? m_seekSlider->value() : 0, durMs);
    }
}

void MediaPlayerWidget::onVideoAvailableChanged(bool available)
{
    m_hasVideo = available;
    m_videoBtn->setEnabled(available);
    m_videoBtn->setChecked(available);
    if (m_videoPip != nullptr) {
        m_videoPip->setTitle(m_activeTitle);
        m_videoPip->setPlayingState(isCurrentlyPlaying());
        m_videoPip->setVisible(available);
        if (available) {
            m_videoPip->repositionInParent();
        }
    }
    refreshIcons();
}

void MediaPlayerWidget::onMuteToggled(bool muted)
{
    m_player->setMuted(muted);
    m_wmf->setMuted(muted);
    refreshIcons();
}

void MediaPlayerWidget::onVolumeChanged(int value)
{
    m_player->setVolume(value);
    m_wmf->setVolume(value);
    if (value == 0 || m_muteBtn->isChecked()) {
        refreshIcons();
    }
}
