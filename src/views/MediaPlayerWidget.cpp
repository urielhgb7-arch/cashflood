/**
 * @file MediaPlayerWidget.cpp
 * @brief Implémentation du lecteur audio/vidéo Windows Media avec réglage des relais radio et PiP.
 * @author Groupe 08
 */

#include "views/MediaPlayerWidget.h"

#include "services/SettingsService.h"
#include "views/UiIcons.h"
#include "views/VideoPipOverlay.h"

#include <QAction>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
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
#include <QPushButton>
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

        // Formulaire d'ajout de station / relais personnalisé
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
        m_nameEdit->setPlaceholderText(QStringLiteral("Ex. BBC World / Bloomberg / Afrobeats..."));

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
            const QString label = QStringLiteral("%1  [%2]\n%3")
                                      .arg(st.title, st.relay, st.subtitle);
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

} // namespace

MediaPlayerWidget::MediaPlayerWidget(QWidget *parent)
    : QWidget(parent)
    , m_player(new QMediaPlayer(this))
{
    initDefaultStations();

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    // Dock inférieur style Windows 11 Media Player (toujours propre en bas)
    auto *dock = new QFrame(this);
    dock->setObjectName(QStringLiteral("mediaDock"));
    dock->setFixedHeight(74);

    auto *dockLayout = new QHBoxLayout(dock);
    dockLayout->setContentsMargins(18, 8, 18, 8);
    dockLayout->setSpacing(14);

    // === 1. Zone gauche : Pochette + Titre/Sous-titre + Relais & Réglages ===
    auto *leftBox = new QHBoxLayout();
    leftBox->setSpacing(10);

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

    m_titleLabel = new QLabel(m_stations.first().title, dock);
    m_titleLabel->setObjectName(QStringLiteral("mediaTitle"));
    m_titleLabel->setMinimumWidth(135);
    m_titleLabel->setMaximumWidth(210);

    m_subtitleLabel = new QLabel(
        QStringLiteral("%1 · Prêt").arg(m_stations.first().relay), dock);
    m_subtitleLabel->setObjectName(QStringLiteral("mediaSubtitle"));
    m_subtitleLabel->setMinimumWidth(135);
    m_subtitleLabel->setMaximumWidth(210);

    metaCol->addWidget(m_titleLabel);
    metaCol->addWidget(m_subtitleLabel);

    m_sourceBtn = new QPushButton(QStringLiteral("Stations ▾"), dock);
    m_sourceBtn->setObjectName(QStringLiteral("mediaSourceBtn"));
    m_sourceBtn->setCursor(Qt::PointingHandCursor);
    m_sourceBtn->setToolTip(QStringLiteral("Choisir un relais et une station radio"));
    m_sourceMenu = new QMenu(m_sourceBtn);
    m_sourceBtn->setMenu(m_sourceMenu);

    m_stationSettingsBtn = makeTransportBtn(QStringLiteral("Réglage des stations & relais radio"), dock);

    leftBox->addWidget(m_artBox);
    leftBox->addLayout(metaCol);
    leftBox->addWidget(m_sourceBtn);
    leftBox->addWidget(m_stationSettingsBtn);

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

    // === 3. Zone droite : Fichier vidéo/audio / URL / Vidéo PiP / Volume ===
    auto *rightBox = new QHBoxLayout();
    rightBox->setSpacing(6);

    m_fileBtn = makeTransportBtn(
        QStringLiteral("Ouvrir une vidéo (YouTube téléchargée MP4/MKV/WEBM) ou un fichier audio"), dock);
    m_urlBtn = makeTransportBtn(QStringLiteral("Ouvrir un flux audio ou vidéo par URL"), dock);

    m_videoBtn = makeTransportBtn(QStringLiteral("Afficher / masquer la vidéo en coin (PiP)"), dock);
    m_videoBtn->setCheckable(true);
    m_videoBtn->setEnabled(false);

    m_muteBtn = makeTransportBtn(QStringLiteral("Couper / rétablir le son"), dock);
    m_muteBtn->setCheckable(true);

    m_volumeSlider = new QSlider(Qt::Horizontal, dock);
    m_volumeSlider->setObjectName(QStringLiteral("mediaVolumeSlider"));
    m_volumeSlider->setRange(0, 100);
    m_volumeSlider->setValue(70);
    m_volumeSlider->setFixedWidth(86);
    m_player->setVolume(70);

    rightBox->addStretch();
    rightBox->addWidget(m_fileBtn);
    rightBox->addWidget(m_urlBtn);
    rightBox->addWidget(m_videoBtn);
    rightBox->addSpacing(4);
    rightBox->addWidget(m_muteBtn);
    rightBox->addWidget(m_volumeSlider);

    dockLayout->addLayout(leftBox, 4);
    dockLayout->addLayout(centerCol, 5);
    dockLayout->addLayout(rightBox, 3);
    outer->addWidget(dock);

    rebuildSourceMenu();

    connect(m_stationSettingsBtn, &QPushButton::clicked, this, &MediaPlayerWidget::openStationSettings);
    connect(m_playBtn, &QPushButton::clicked, this, &MediaPlayerWidget::onPlayPause);
    connect(m_stopBtn, &QPushButton::clicked, this, &MediaPlayerWidget::onStop);
    connect(m_prevBtn, &QPushButton::clicked, this, &MediaPlayerWidget::onPrevStation);
    connect(m_nextBtn, &QPushButton::clicked, this, &MediaPlayerWidget::onNextStation);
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

void MediaPlayerWidget::initDefaultStations()
{
    m_stations = {
        {QStringLiteral("Radio France"), QStringLiteral("France Info"),
         QStringLiteral("Actualités & Économie · En direct"),
         QUrl(QStringLiteral("https://icecast.radiofrance.fr/franceinfo-midfi.mp3")), false},
        {QStringLiteral("Radio France"), QStringLiteral("France Inter"),
         QStringLiteral("Généraliste & Débats · En direct"),
         QUrl(QStringLiteral("https://icecast.radiofrance.fr/franceinter-midfi.mp3")), false},
        {QStringLiteral("Radio France"), QStringLiteral("France Culture"),
         QStringLiteral("Économie & Savoirs · En direct"),
         QUrl(QStringLiteral("https://icecast.radiofrance.fr/franceculture-midfi.mp3")), false},
        {QStringLiteral("Radio France"), QStringLiteral("FIP"),
         QStringLiteral("Musique éclectique sans pub"),
         QUrl(QStringLiteral("https://icecast.radiofrance.fr/fip-midfi.mp3")), false},
        {QStringLiteral("SomaFM"), QStringLiteral("Groove Salad"),
         QStringLiteral("Musique Focus · Ambient / Downtempo"),
         QUrl(QStringLiteral("https://ice1.somafm.com/groovesalad-128-mp3")), false},
        {QStringLiteral("SomaFM"), QStringLiteral("Lush"),
         QStringLiteral("Ambiance calme · Voix & Électro"),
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
        QAction *act = sub->addAction(QStringLiteral("%1 — %2").arg(st.title, st.subtitle));
        connect(act, &QAction::triggered, this, [this, i]() { playStation(i); });
    }

    m_sourceMenu->addSeparator();
    QAction *cfgAct = m_sourceMenu->addAction(QStringLiteral("Réglage des stations & relais..."));
    connect(cfgAct, &QAction::triggered, this, &MediaPlayerWidget::openStationSettings);

    QAction *fileAct = m_sourceMenu->addAction(QStringLiteral("Ouvrir vidéo / fichier local..."));
    connect(fileAct, &QAction::triggered, this, &MediaPlayerWidget::onOpenFile);

    QAction *urlAct = m_sourceMenu->addAction(QStringLiteral("Ouvrir une URL de flux / vidéo..."));
    connect(urlAct, &QAction::triggered, this, &MediaPlayerWidget::onOpenUrl);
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

void MediaPlayerWidget::setDarkTheme(bool dark)
{
    m_dark = dark;
    refreshIcons();
    if (m_videoPip != nullptr) {
        m_videoPip->setDarkTheme(dark);
    }
}

void MediaPlayerWidget::refreshIcons()
{
    const QColor fg = m_dark ? QColor(QStringLiteral("#E2E8F0")) : QColor(QStringLiteral("#18181B"));
    const QColor muted = m_dark ? QColor(QStringLiteral("#94A3B8")) : QColor(QStringLiteral("#52525B"));
    const QColor playFg = m_dark ? QColor(QStringLiteral("#042F2E")) : QColor(QStringLiteral("#FFFFFF"));
    const QColor artFg = m_dark ? QColor(QStringLiteral("#2DD4BF")) : QColor(QStringLiteral("#0F766E"));

    m_artIcon->setPixmap(UiIcons::icon(m_hasVideo ? UiIcons::Kind::Video : UiIcons::Kind::MusicNote,
                                       artFg, 22).pixmap(22, 22));
    m_stationSettingsBtn->setIcon(UiIcons::icon(UiIcons::Kind::Settings, muted, 15));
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
        playStation(m_currentStation);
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
    if (m_videoPip != nullptr) {
        m_videoPip->setVisible(false);
    }
    m_subtitleLabel->setText(QStringLiteral("Arrêté"));
    m_elapsedLabel->setText(QStringLiteral("00:00"));
    refreshIcons();
}

void MediaPlayerWidget::onPrevStation()
{
    if (m_stations.isEmpty()) {
        return;
    }
    m_currentStation = (m_currentStation - 1 + m_stations.size()) % m_stations.size();
    playStation(m_currentStation);
}

void MediaPlayerWidget::onNextStation()
{
    if (m_stations.isEmpty()) {
        return;
    }
    m_currentStation = (m_currentStation + 1) % m_stations.size();
    playStation(m_currentStation);
}

void MediaPlayerWidget::playStation(int index)
{
    if (index < 0 || index >= m_stations.size()) {
        return;
    }
    m_currentStation = index;
    const RadioStation &st = m_stations.at(index);
    playMedia(st.url, st.title, QStringLiteral("%1 · %2").arg(st.relay, st.subtitle));
}

void MediaPlayerWidget::onOpenFile()
{
    const QString path = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("Ouvrir une vidéo (YouTube, cours) ou un fichier audio"),
        QString(),
        QStringLiteral("Médias (*.mp4 *.mkv *.webm *.avi *.mov *.wmv *.mp3 *.wav *.ogg *.m4a);;Tous (*.*)"));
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
        QStringLiteral("URL du flux (radio MP3/AAC ou vidéo MP4 directe) :"),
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
    m_activeTitle = title;
    m_titleLabel->setText(title);
    m_subtitleLabel->setText(subtitle);
    m_hasVideo = false;
    m_videoBtn->setChecked(false);
    m_videoBtn->setEnabled(false);
    if (m_videoPip != nullptr) {
        m_videoPip->setVisible(false);
        m_videoPip->setTitle(title);
    }
    m_durationLabel->setText(QStringLiteral("LIVE"));
    m_seekSlider->setRange(0, 0);
    m_seekSlider->setEnabled(false);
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
    if (m_videoPip != nullptr) {
        m_videoPip->setTitle(m_activeTitle);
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
    refreshIcons();
}

void MediaPlayerWidget::onVolumeChanged(int value)
{
    m_player->setVolume(value);
    if (value == 0 || m_muteBtn->isChecked()) {
        refreshIcons();
    }
}
