/**
 * @file MainWindow.h
 * @brief Fenêtre principale de Ca$hfl00d : barre horizontale, lecteur média, bouton rond flottant animé.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_MAINWINDOW_H
#define CASHFLOOD_VIEWS_MAINWINDOW_H

#include "models/Enums.h"

#include <QMainWindow>

class AppContext;
class FloatingThemeButton;
class MediaPlayerWidget;
class QButtonGroup;
class QLabel;
class QPushButton;
class QStackedWidget;
class QSystemTrayIcon;
class ThemeManager;
class VideoPipOverlay;

/**
 * @brief Orchestre les 9 vues principales via une barre horizontale unifiée,
 *        un lecteur audio/vidéo Windows-style avec PiP, des notifications PC
 *        et un bouton rond flottant déclenchant une transition radiale clair/sombre.
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(AppContext &context, QWidget *parent = nullptr);

public slots:
    void navigateToPage(int index);

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void onToggleThemeAnimated();
    void onQuickAddTransaction();
    void showBudgetAlert(int budgetId);
    void notifyDesktop(const QString &title, const QString &message, bool isWarning = false);
    void onResetRequested();
    void onLoadDemoRequested();
    void updateTopBalance();
    void updateThemeChrome(ThemeMode mode);

private:
    void setupLayout();
    void setupToolsMenu(QPushButton *toolsBtn);
    void setupSystemTray();
    void checkStartupInsights();
    void positionFloatingButton();

    AppContext &m_context;
    ThemeManager *m_themeManager = nullptr;
    QButtonGroup *m_navGroup = nullptr;
    QStackedWidget *m_stack = nullptr;
    QLabel *m_balancePill = nullptr;
    MediaPlayerWidget *m_mediaPlayer = nullptr;
    VideoPipOverlay *m_videoPip = nullptr;
    FloatingThemeButton *m_floatingThemeBtn = nullptr;
    QSystemTrayIcon *m_trayIcon = nullptr;
};

#endif // CASHFLOOD_VIEWS_MAINWINDOW_H
