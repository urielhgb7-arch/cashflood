/**
 * @file SettingsDialog.h
 * @brief Dialogue des préférences utilisateur (thème clair/sombre, données de démonstration) (B1).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_SETTINGSDIALOG_H
#define CASHFLOOD_VIEWS_SETTINGSDIALOG_H

#include <QDialog>
#include <QGroupBox>
#include <QPushButton>

class AppContext;
class QCheckBox;
class QComboBox;
class ThemeManager;

/**
 * @brief Dialogue des préférences utilisateur et de la Zone de danger (actions destructrices).
 */
class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    /**
     * @brief Construit la fenêtre des paramètres et sa section Zone de danger.
     * @param context Contexte applicatif centralisé.
     * @param themeManager Gestionnaire de thème clair/sombre.
     * @param parent Fenêtre parente éventuelle.
     * @param focusDanger Met le focus clavier initial sur la Zone de danger si true.
     */
    SettingsDialog(AppContext &context,
                   ThemeManager &themeManager,
                   QWidget *parent = nullptr,
                   bool focusDanger = false);

private:
    /** @brief Construit le groupe Zone de danger avec les actions destructrices. */
    QGroupBox *buildDangerZone(QPushButton *pinBtn, bool focusDanger);
    /** @brief Efface toutes les données financières après confirmation. */
    void onResetAllData();
    /** @brief Remplace la base actuelle par les données de démonstration. */
    void onReplaceWithDemoData();
    /** @brief Supprime les règles automatiques et les tirelires d'épargne. */
    void onClearRulesAndBuckets();
    /** @brief Désactive le verrouillage PIN après vérification du code actuel. */
    void onRemovePinLock(QPushButton *pinBtn, QPushButton *removePinBtn);

    AppContext &m_context;
    ThemeManager &m_themeManager;
    QComboBox *m_themeCombo = nullptr;
    QCheckBox *m_desktopNotifCheck = nullptr;
};

#endif // CASHFLOOD_VIEWS_SETTINGSDIALOG_H
