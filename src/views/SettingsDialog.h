/**
 * @file SettingsDialog.h
 * @brief Dialogue des préférences utilisateur (thème clair/sombre, données de démonstration) (B1).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_SETTINGSDIALOG_H
#define CASHFLOOD_VIEWS_SETTINGSDIALOG_H

#include <QDialog>

class AppContext;
class QCheckBox;
class QComboBox;
class ThemeManager;

class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    SettingsDialog(AppContext &context,
                   ThemeManager &themeManager,
                   QWidget *parent = nullptr);

private:
    AppContext &m_context;
    ThemeManager &m_themeManager;
    QComboBox *m_themeCombo = nullptr;
    QCheckBox *m_desktopNotifCheck = nullptr;
};

#endif // CASHFLOOD_VIEWS_SETTINGSDIALOG_H
