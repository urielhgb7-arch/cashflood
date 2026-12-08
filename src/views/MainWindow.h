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
class SimulatorWindow;
class ThemeManager;
class VideoPipOverlay;

/**
 * @brief Fenetre principale de l'application (navigation, lecteur media, themes, notifications).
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
    SimulatorWindow *m_simulatorWindow = nullptr;
};

#endif // CASHFLOOD_VIEWS_MAINWINDOW_H
