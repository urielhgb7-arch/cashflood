/**
 * @file SettingsView.cpp
 * @brief Implémentation de la page Paramètres du Dock avec mini-écrans d'aperçu des thèmes.
 * @author Groupe 08
 */

#include "views/SettingsView.h"

#include "services/AppContext.h"
#include "services/SettingsService.h"
#include "views/DocumentExportDialog.h"
#include "views/ImportExportDialog.h"
#include "views/PinLockDialog.h"
#include "views/ThemeManager.h"
#include "views/UiIcons.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QVariant>

/**
 * @brief Carte cliquable dessinant un véritable mini-écran Ca$hfl00d pour prévisualiser un thème.
 */
class SettingsView::ThemeMiniScreenCard : public QPushButton
{
public:
    ThemeMiniScreenCard(const ThemePresetInfo &preset, QWidget *parent = nullptr)
        : QPushButton(parent)
        , m_preset(preset)
    {
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
        setFixedSize(220, 152);
        setToolTip(QStringLiteral("Appliquer le thème %1").arg(preset.name));
    }

    QString presetId() const { return m_preset.id; }

    void setPreviewDark(bool dark)
    {
        m_dark = dark;
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event)
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const bool selected = isChecked();
        const bool hovered = underMouse();

        const QColor bg = m_dark ? QColor(QStringLiteral("#141611")) : QColor(QStringLiteral("#FFFFFF"));
        const QColor accent = m_dark ? QColor(m_preset.darkAccent) : QColor(m_preset.lightAccent);
        const QColor border = selected
                                  ? accent
                                  : (hovered ? QColor(QStringLiteral("#8E9481"))
                                             : (m_dark ? QColor(QStringLiteral("#2B3023"))
                                                       : QColor(QStringLiteral("#DCDED3"))));

        // Cadre extérieur de la carte
        const QRectF cardRect = QRectF(rect()).adjusted(2, 2, -2, -2);
        p.setBrush(bg);
        p.setPen(QPen(border, selected ? 2.2 : 1.0));
        p.drawRoundedRect(cardRect, 12, 12);

        // Mini-écran intérieur réaliste
        const QRectF screen(cardRect.left() + 10, cardRect.top() + 10, cardRect.width() - 20, 92);
        const QColor screenBg = m_dark ? QColor(QStringLiteral("#0B0C09")) : QColor(QStringLiteral("#EFEFE9"));
        const QColor panelBg = m_dark ? QColor(QStringLiteral("#181B14")) : QColor(QStringLiteral("#FFFFFF"));
        const QColor barStroke = m_dark ? QColor(QStringLiteral("#2F3427")) : QColor(QStringLiteral("#DCDED3"));

        p.setBrush(screenBg);
        p.setPen(QPen(barStroke, 1.0));
        p.drawRoundedRect(screen, 8, 8);

        // Topbar miniature + pastille action accentuée
        const QRectF topStrip(screen.left() + 6, screen.top() + 6, screen.width() - 12, 12);
        p.setBrush(panelBg);
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(topStrip, 4, 4);
        p.setBrush(accent);
        p.drawRoundedRect(QRectF(topStrip.right() - 28, topStrip.top() + 2, 24, 8), 3, 3);

        // Carte KPI gauche + mini histogramme droite
        const QRectF kpiMini(screen.left() + 6, screen.top() + 23, 74, 46);
        p.setBrush(panelBg);
        p.setPen(QPen(barStroke, 0.8));
        p.drawRoundedRect(kpiMini, 5, 5);
        p.setPen(Qt::NoPen);
        p.setBrush(accent);
        p.drawRoundedRect(QRectF(kpiMini.left() + 6, kpiMini.top() + 7, 34, 6), 2, 2);
        p.setBrush(m_dark ? QColor(QStringLiteral("#5A604E")) : QColor(QStringLiteral("#C5C8BA")));
        p.drawRoundedRect(QRectF(kpiMini.left() + 6, kpiMini.top() + 19, 52, 4), 2, 2);
        p.drawRoundedRect(QRectF(kpiMini.left() + 6, kpiMini.top() + 28, 40, 4), 2, 2);

        const QRectF chartMini(kpiMini.right() + 6, screen.top() + 23, screen.right() - kpiMini.right() - 12, 46);
        p.setBrush(panelBg);
        p.setPen(QPen(barStroke, 0.8));
        p.drawRoundedRect(chartMini, 5, 5);
        p.setPen(Qt::NoPen);
        const int heights[5] = {14, 24, 18, 30, 22};
        for (int i = 0; i < 5; ++i) {
            const qreal bx = chartMini.left() + 8 + i * 16;
            const qreal bh = heights[i];
            p.setBrush(i == 3 ? accent : (m_dark ? QColor(QStringLiteral("#2F3427")) : QColor(QStringLiteral("#D5D8CC"))));
            p.drawRoundedRect(QRectF(bx, chartMini.bottom() - 6 - bh, 10, bh), 2, 2);
        }

        // Mini Dock flottant en bas du mini-écran
        const QRectF miniDock(screen.center().x() - 34, screen.bottom() - 15, 68, 10);
        p.setBrush(panelBg);
        p.setPen(QPen(barStroke, 0.8));
        p.drawRoundedRect(miniDock, 5, 5);
        p.setPen(Qt::NoPen);
        for (int i = 0; i < 4; ++i) {
            p.setBrush(i == 1 ? accent : (m_dark ? QColor(QStringLiteral("#3B4031")) : QColor(QStringLiteral("#D0D3C6"))));
            p.drawRoundedRect(QRectF(miniDock.left() + 7 + i * 15, miniDock.top() + 2, 9, 6), 2, 2);
        }

        // Nom & sous-titre en bas de la carte
        const QColor titleCol = m_dark ? QColor(QStringLiteral("#F3F5EE")) : QColor(QStringLiteral("#11130C"));
        const QColor mutedCol = m_dark ? QColor(QStringLiteral("#939A87")) : QColor(QStringLiteral("#5B6050"));

        QFont tf = font();
        tf.setBold(true);
        tf.setPointSize(10);
        p.setFont(tf);
        p.setPen(titleCol);
        p.drawText(QRectF(cardRect.left() + 12, screen.bottom() + 7, cardRect.width() - 48, 18),
                   Qt::AlignLeft | Qt::AlignVCenter,
                   m_preset.name);

        QFont sf = font();
        sf.setPointSize(8);
        p.setFont(sf);
        p.setPen(mutedCol);
        p.drawText(QRectF(cardRect.left() + 12, screen.bottom() + 25, cardRect.width() - 24, 15),
                   Qt::AlignLeft | Qt::AlignVCenter,
                   m_preset.subtitle);

        if (selected) {
            const QRectF badge(cardRect.right() - 28, screen.bottom() + 10, 18, 18);
            p.setBrush(accent);
            p.setPen(Qt::NoPen);
            p.drawEllipse(badge);
            const QColor checkInk = m_dark ? QColor(m_preset.darkAccentInk) : QColor(m_preset.lightAccentInk);
            p.setPen(QPen(checkInk, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawLine(QPointF(badge.left() + 4.5, badge.center().y()),
                       QPointF(badge.center().x() - 1, badge.bottom() - 5));
            p.drawLine(QPointF(badge.center().x() - 1, badge.bottom() - 5),
                       QPointF(badge.right() - 4.5, badge.top() + 5));
        }
    }

private:
    ThemePresetInfo m_preset;
    bool m_dark = false;
};

SettingsView::SettingsView(AppContext &context, ThemeManager &themeManager, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
    , m_themeManager(themeManager)
{
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    auto *content = new QWidget(scroll);
    content->setObjectName(QStringLiteral("scrollContent"));
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(24, 20, 24, 24);
    layout->setSpacing(14);

    // En-tête
    auto *title = new QLabel(QStringLiteral("Paramètres & Apparence"), content);
    title->setProperty("pageTitle", true);
    auto *subtitle = new QLabel(
        QStringLiteral("Personnalisez les thèmes visuels, la devise, l'automatisation et la sécurité de votre espace."),
        content);
    subtitle->setProperty("pageSubtitle", true);
    layout->addWidget(title);
    layout->addWidget(subtitle);

    // === 1. Thèmes visuels (mini-écrans + Clair/Sombre + Grain) ===
    auto *themeCard = new QFrame(content);
    themeCard->setProperty("card", true);
    auto *themeLay = new QVBoxLayout(themeCard);
    themeLay->setContentsMargins(16, 14, 16, 16);
    themeLay->setSpacing(12);

    auto *themeHead = new QHBoxLayout();
    auto *themeTitle = new QLabel(QStringLiteral("Thèmes visuels"), themeCard);
    themeTitle->setProperty("sectionTitle", true);

    m_lightBtn = new QPushButton(QStringLiteral("Mode Clair"), themeCard);
    m_lightBtn->setCheckable(true);
    m_lightBtn->setProperty("segment", true);
    m_lightBtn->setCursor(Qt::PointingHandCursor);

    m_darkBtn = new QPushButton(QStringLiteral("Mode Sombre"), themeCard);
    m_darkBtn->setCheckable(true);
    m_darkBtn->setProperty("segment", true);
    m_darkBtn->setCursor(Qt::PointingHandCursor);

    auto *modeGroup = new QButtonGroup(themeCard);
    modeGroup->setExclusive(true);
    modeGroup->addButton(m_lightBtn);
    modeGroup->addButton(m_darkBtn);

    themeHead->addWidget(themeTitle, 1);
    themeHead->addWidget(m_lightBtn);
    themeHead->addWidget(m_darkBtn);
    themeLay->addLayout(themeHead);

    auto *presetsRow = new QHBoxLayout();
    presetsRow->setSpacing(12);
    auto *presetGroup = new QButtonGroup(themeCard);
    presetGroup->setExclusive(true);
    for (const ThemePresetInfo &info : ThemeManager::availablePresets()) {
        auto *cardBtn = new ThemeMiniScreenCard(info, themeCard);
        presetGroup->addButton(cardBtn);
        m_presetCards.append(cardBtn);
        presetsRow->addWidget(cardBtn);
        connect(cardBtn, &QPushButton::clicked, this, [this, cardBtn]() {
            m_context.settings().setThemePreset(cardBtn->presetId());
        });
    }
    presetsRow->addStretch();
    themeLay->addLayout(presetsRow);

    auto *grainRow = new QHBoxLayout();
    grainRow->setSpacing(8);
    auto *grainLbl = new QLabel(QStringLiteral("Texture grainée de fond :"), themeCard);
    grainLbl->setProperty("muted", true);
    grainRow->addWidget(grainLbl);

    auto *grainGroup = new QButtonGroup(themeCard);
    grainGroup->setExclusive(true);
    const char *grainNames[] = {"Désactivé", "Subtil", "Prononcé"};
    for (int lvl = 0; lvl < 3; ++lvl) {
        auto *gb = new QPushButton(QString::fromUtf8(grainNames[lvl]), themeCard);
        gb->setCheckable(true);
        gb->setProperty("segment", true);
        gb->setCursor(Qt::PointingHandCursor);
        grainGroup->addButton(gb, lvl);
        m_grainBtns.append(gb);
        grainRow->addWidget(gb);
        connect(gb, &QPushButton::clicked, this, [this, lvl]() {
            m_context.settings().setGrainLevel(lvl);
        });
    }
    grainRow->addStretch();
    themeLay->addLayout(grainRow);
    layout->addWidget(themeCard);

    // === 2. Préférences générales & Automatisation ===
    auto *prefsRow = new QHBoxLayout();
    prefsRow->setSpacing(14);

    auto *genCard = new QFrame(content);
    genCard->setProperty("card", true);
    auto *genLay = new QVBoxLayout(genCard);
    genLay->setContentsMargins(16, 14, 16, 16);
    genLay->setSpacing(10);

    auto *genTitle = new QLabel(QStringLiteral("Général & Automatisation"), genCard);
    genTitle->setProperty("sectionTitle", true);
    genLay->addWidget(genTitle);

    auto *curRow = new QHBoxLayout();
    curRow->addWidget(new QLabel(QStringLiteral("Devise par défaut :"), genCard));
    m_currencyCombo = new QComboBox(genCard);
    m_currencyCombo->addItems({QStringLiteral("XOF"), QStringLiteral("EUR"), QStringLiteral("USD"), QStringLiteral("GBP")});
    curRow->addWidget(m_currencyCombo);
    curRow->addStretch();
    genLay->addLayout(curRow);

    m_autoStartupCheck = new QCheckBox(
        QStringLiteral("Exécuter automatiquement les échéances & virements dus au démarrage"), genCard);
    genLay->addWidget(m_autoStartupCheck);

    auto *notifRow = new QHBoxLayout();
    m_notifCheck = new QCheckBox(QStringLiteral("Notifications PC système (budgets, virements, exports)"), genCard);
    auto *testNotifBtn = new QPushButton(QStringLiteral("Tester"), genCard);
    testNotifBtn->setCursor(Qt::PointingHandCursor);
    notifRow->addWidget(m_notifCheck, 1);
    notifRow->addWidget(testNotifBtn);
    genLay->addLayout(notifRow);
    genLay->addStretch();

    // === 3. Confidentialité, Sécurité PIN & Portabilité ===
    auto *secCard = new QFrame(content);
    secCard->setProperty("card", true);
    auto *secLay = new QVBoxLayout(secCard);
    secLay->setContentsMargins(16, 14, 16, 16);
    secLay->setSpacing(10);

    auto *secTitle = new QLabel(QStringLiteral("Confidentialité & Sauvegardes"), secCard);
    secTitle->setProperty("sectionTitle", true);
    secLay->addWidget(secTitle);

    m_privacyCheck = new QCheckBox(QStringLiteral("Mode Discret par défaut (flouter montants - Ctrl+H)"), secCard);
    secLay->addWidget(m_privacyCheck);

    auto *secBtnRow = new QHBoxLayout();
    m_pinBtn = new QPushButton(secCard);
    m_pinBtn->setCursor(Qt::PointingHandCursor);
    auto *exportBtn = new QPushButton(QStringLiteral("Exports PDF / CSV / JSON"), secCard);
    exportBtn->setCursor(Qt::PointingHandCursor);
    auto *importBtn = new QPushButton(QStringLiteral("Importer CSV / JSON"), secCard);
    importBtn->setCursor(Qt::PointingHandCursor);
    secBtnRow->addWidget(m_pinBtn);
    secBtnRow->addWidget(exportBtn);
    secBtnRow->addWidget(importBtn);
    secLay->addLayout(secBtnRow);
    secLay->addStretch();

    prefsRow->addWidget(genCard, 1);
    prefsRow->addWidget(secCard, 1);
    layout->addLayout(prefsRow);

    // === 4. Zone de danger ===
    m_dangerGroup = new QGroupBox(QStringLiteral("Zone de danger"), content);
    m_dangerGroup->setObjectName(QStringLiteral("dangerZoneGroup"));
    auto *dangerLay = new QVBoxLayout(m_dangerGroup);
    dangerLay->setSpacing(8);

    auto *warnLbl = new QLabel(
        QStringLiteral("Actions irréversibles sur votre base SQLite locale : chaque opération demande une confirmation explicite."),
        m_dangerGroup);
    warnLbl->setWordWrap(true);
    dangerLay->addWidget(warnLbl);

    const QColor dangerCol(QStringLiteral("#DC2626"));
    auto *resetBtn = new QPushButton(QStringLiteral("Réinitialiser toutes les données..."), m_dangerGroup);
    resetBtn->setProperty("danger", true);
    resetBtn->setIcon(UiIcons::icon(UiIcons::Kind::Trash, dangerCol, 15));
    resetBtn->setCursor(Qt::PointingHandCursor);

    auto *demoBtn = new QPushButton(QStringLiteral("Écraser par les données démo..."), m_dangerGroup);
    demoBtn->setProperty("danger", true);
    demoBtn->setIcon(UiIcons::icon(UiIcons::Kind::Stocks, dangerCol, 15));
    demoBtn->setCursor(Qt::PointingHandCursor);

    auto *rulesBtn = new QPushButton(QStringLiteral("Effacer règles auto & tirelires..."), m_dangerGroup);
    rulesBtn->setProperty("danger", true);
    rulesBtn->setIcon(UiIcons::icon(UiIcons::Kind::Categories, dangerCol, 15));
    rulesBtn->setCursor(Qt::PointingHandCursor);

    m_removePinBtn = new QPushButton(QStringLiteral("Supprimer le code PIN..."), m_dangerGroup);
    m_removePinBtn->setProperty("danger", true);
    m_removePinBtn->setIcon(UiIcons::icon(UiIcons::Kind::Lock, dangerCol, 15));
    m_removePinBtn->setCursor(Qt::PointingHandCursor);

    auto *dangerGrid = new QGridLayout();
    dangerGrid->setSpacing(8);
    dangerGrid->addWidget(resetBtn, 0, 0);
    dangerGrid->addWidget(demoBtn, 0, 1);
    dangerGrid->addWidget(rulesBtn, 1, 0);
    dangerGrid->addWidget(m_removePinBtn, 1, 1);
    dangerLay->addLayout(dangerGrid);

    layout->addWidget(m_dangerGroup);
    layout->addStretch();

    scroll->setWidget(content);
    outer->addWidget(scroll);

    // Connexions
    connect(m_lightBtn, &QPushButton::clicked, this, [this]() { m_context.settings().setThemeMode(ThemeMode::Light); });
    connect(m_darkBtn, &QPushButton::clicked, this, [this]() { m_context.settings().setThemeMode(ThemeMode::Dark); });
    connect(m_currencyCombo, &QComboBox::currentTextChanged, this, [this](const QString &cur) {
        m_context.settings().setDefaultCurrency(cur);
    });
    connect(m_autoStartupCheck, &QCheckBox::toggled, this, [this](bool v) {
        m_context.settings().setAutoGenerateOnStartup(v);
    });
    connect(m_notifCheck, &QCheckBox::toggled, this, [this](bool v) {
        m_context.settings().setDesktopNotificationsEnabled(v);
    });
    connect(testNotifBtn, &QPushButton::clicked, this, [this]() {
        m_context.settings().setDesktopNotificationsEnabled(m_notifCheck->isChecked());
        m_context.pushNotification(
            QStringLiteral("Ca$hfl00d : Notifications actives"),
            QStringLiteral("Alertes PC opérationnelles pour vos budgets, virements et rapports PDF."));
    });
    connect(m_privacyCheck, &QCheckBox::toggled, this, [this](bool v) {
        m_context.settings().setPrivacyModeEnabled(v);
    });
    connect(m_pinBtn, &QPushButton::clicked, this, [this]() {
        PinLockDialog dlg(m_context.settings(), PinLockDialog::Mode::Configure, this);
        if (dlg.exec() == QDialog::Accepted) {
            refreshState();
        }
    });
    connect(exportBtn, &QPushButton::clicked, this, [this]() {
        DocumentExportDialog dlg(m_context, this);
        dlg.exec();
    });
    connect(importBtn, &QPushButton::clicked, this, [this]() {
        ImportExportDialog dlg(m_context, this);
        dlg.exec();
    });
    connect(resetBtn, &QPushButton::clicked, this, &SettingsView::onResetAllData);
    connect(demoBtn, &QPushButton::clicked, this, &SettingsView::onReplaceWithDemoData);
    connect(rulesBtn, &QPushButton::clicked, this, &SettingsView::onClearRulesAndBuckets);
    connect(m_removePinBtn, &QPushButton::clicked, this, &SettingsView::onRemovePinLock);

    connect(&m_context.settings(), &SettingsService::themeModeChanged, this, &SettingsView::refreshState);
    connect(&m_context.settings(), &SettingsService::themePresetChanged, this, &SettingsView::refreshState);
    connect(&m_context.settings(), &SettingsService::grainLevelChanged, this, &SettingsView::refreshState);
    connect(&m_context.settings(), &SettingsService::privacyModeChanged, this, &SettingsView::refreshState);
    connect(&m_context, &AppContext::dataReset, this, &SettingsView::refreshState);

    refreshState();
}

void SettingsView::focusDangerZone()
{
    if (m_dangerGroup != nullptr) {
        m_dangerGroup->setFocus();
    }
}

void SettingsView::refreshState()
{
    const bool dark = (m_themeManager.currentMode() == ThemeMode::Dark);
    const QString activePreset = m_context.settings().themePreset();
    const int grain = m_context.settings().grainLevel();

    m_lightBtn->setChecked(!dark);
    m_darkBtn->setChecked(dark);

    for (ThemeMiniScreenCard *card : m_presetCards) {
        card->setPreviewDark(dark);
        card->setChecked(card->presetId() == activePreset);
    }

    for (int i = 0; i < m_grainBtns.size(); ++i) {
        m_grainBtns.at(i)->setChecked(i == grain);
    }

    m_currencyCombo->blockSignals(true);
    const int cIdx = m_currencyCombo->findText(m_context.settings().defaultCurrency());
    m_currencyCombo->setCurrentIndex(cIdx >= 0 ? cIdx : 0);
    m_currencyCombo->blockSignals(false);

    m_autoStartupCheck->blockSignals(true);
    m_autoStartupCheck->setChecked(m_context.settings().autoGenerateOnStartup());
    m_autoStartupCheck->blockSignals(false);

    m_notifCheck->blockSignals(true);
    m_notifCheck->setChecked(m_context.settings().desktopNotificationsEnabled());
    m_notifCheck->blockSignals(false);

    m_privacyCheck->blockSignals(true);
    m_privacyCheck->setChecked(m_context.settings().privacyModeEnabled());
    m_privacyCheck->blockSignals(false);

    const bool hasPin = m_context.settings().hasPinLock();
    m_pinBtn->setText(hasPin ? QStringLiteral("Modifier / Configurer le PIN...")
                             : QStringLiteral("Configurer un code PIN..."));
    m_removePinBtn->setEnabled(hasPin);
}

void SettingsView::onResetAllData()
{
    const auto answer = QMessageBox::warning(
        this,
        QStringLiteral("Réinitialiser toutes les données"),
        QStringLiteral("Cette action supprime définitivement tous vos comptes, transactions, budgets, "
                       "dettes, étiquettes, virements et récurrences.\n\nVoulez-vous vraiment continuer ?"),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }
    if (!m_context.resetAllData()) {
        QMessageBox::critical(this, QStringLiteral("Erreur"), m_context.lastError());
        return;
    }
    m_context.pushNotification(QStringLiteral("Zone de danger"),
                               QStringLiteral("Toutes les données financières ont été réinitialisées."),
                               true);
    QMessageBox::information(this, QStringLiteral("Réinitialisation effectuée"),
                             QStringLiteral("La base locale a été remise à zéro."));
}

void SettingsView::onReplaceWithDemoData()
{
    const auto answer = QMessageBox::warning(
        this,
        QStringLiteral("Écraser par les données de démonstration"),
        QStringLiteral("Toutes vos données actuelles seront remplacées par le jeu de démonstration.\n\nContinuer ?"),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }
    if (!m_context.resetAllData() || !m_context.loadDemoData()) {
        QMessageBox::critical(this, QStringLiteral("Erreur"), m_context.lastError());
        return;
    }
    m_context.pushNotification(QStringLiteral("Données de démonstration"),
                               QStringLiteral("La base a été remplacée par le jeu de démonstration."),
                               false);
}

void SettingsView::onClearRulesAndBuckets()
{
    const auto answer = QMessageBox::warning(
        this,
        QStringLiteral("Effacer règles et tirelires"),
        QStringLiteral("Supprimer toutes les règles automatiques et toutes les tirelires actives ?"),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }
    if (!m_context.settings().saveAutoCategoryRules({})
        || !m_context.settings().saveSavingsBuckets({})) {
        QMessageBox::critical(this, QStringLiteral("Erreur"),
                              QStringLiteral("Impossible d'effacer les paramètres enregistrés."));
        return;
    }
    QMessageBox::information(this, QStringLiteral("Suppression effectuée"),
                             QStringLiteral("Les règles automatiques et tirelires ont été effacées."));
}

void SettingsView::onRemovePinLock()
{
    if (!m_context.settings().hasPinLock()) {
        return;
    }
    PinLockDialog verifyDlg(m_context.settings(), PinLockDialog::Mode::Unlock, this);
    if (verifyDlg.exec() != QDialog::Accepted) {
        return;
    }
    if (!m_context.settings().clearPinCode()) {
        QMessageBox::critical(this, QStringLiteral("Erreur"),
                              QStringLiteral("Impossible de supprimer le code PIN."));
        return;
    }
    refreshState();
    QMessageBox::information(this, QStringLiteral("PIN supprimé"),
                             QStringLiteral("Le verrouillage par code PIN a été désactivé."));
}
