/**
 * @file MainWindow.h
 * @brief Fenêtre principale Ca$hfl00d : Dock macOS, fond grainé 60/30/10, Ctrl+K, PIN et transitions.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_MAINWINDOW_H
#define CASHFLOOD_VIEWS_MAINWINDOW_H

#include "models/Enums.h"
#include "views/UiIcons.h"

#include <QAction>
#include <QList>
#include <QMainWindow>
#include <QPair>

class AppContext;
class FloatingThemeButton;
class MacDockWidget;
class MediaPlayerWidget;
class QLabel;
class QPushButton;
class QStackedWidget;
class QSystemTrayIcon;
class SettingsView;
class SimulatorWindow;
class StockView;
class ThemeManager;
class VideoPipOverlay;

/**
 * @brief Fenêtre principale unifiant le Dock macOS, la barre supérieure épurée,
 *        le fond grainé Volt Chartreuse et la palette de commandes Ctrl+K.
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(AppContext &context, QWidget *parent = nullptr);
    ~MainWindow() override;

public slots:
    void navigateToPage(int index);
    void openSimulator();
    void openCommandPalette();
    void openExportCenter();
    void openDangerZone();
    void togglePrivacyMode();
    void toggleMediaDock();

protected:
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private slots:
    void onToggleThemeAnimated();
    void onQuickAddTransaction();
    void onQuickTransfer();
    void showBudgetAlert(int budgetId);
    void notifyDesktop(const QString &title, const QString &message, bool isWarning = false);
    void onResetRequested();
    void onLoadDemoRequested();
    void updateTopBalance();
    void updateDockBadges();
    void updateThemeChrome(ThemeMode mode);

private:
    void setupLayout();
    void setupToolsMenu(QPushButton *toolsBtn);
    void refreshToolsMenuIcons(bool isDark);
    void setupSystemTray();
    void checkStartupInsights();
    void positionOverlays();

    AppContext &m_context;
    ThemeManager *m_themeManager = nullptr;
    QStackedWidget *m_stack = nullptr;
    QLabel *m_routeTitle = nullptr;
    QLabel *m_balancePill = nullptr;
    QPushButton *m_privacyBtn = nullptr;
    QPushButton *m_toolsBtn = nullptr;
    QList<QPair<QAction *, UiIcons::Kind>> m_toolsActions;
    QList<QPair<QPushButton *, UiIcons::Kind>> m_dangerMenuButtons;
    MediaPlayerWidget *m_mediaPlayer = nullptr;
    VideoPipOverlay *m_videoPip = nullptr;
    FloatingThemeButton *m_floatingThemeBtn = nullptr;
    MacDockWidget *m_dock = nullptr;
    QSystemTrayIcon *m_trayIcon = nullptr;
    SimulatorWindow *m_simulatorWindow = nullptr;
    StockView *m_stockView = nullptr;
    SettingsView *m_settingsView = nullptr;
};

#endif // CASHFLOOD_VIEWS_MAINWINDOW_H
