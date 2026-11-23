/**
 * @file MainWindow.h
 * @brief Fenêtre principale de l'application Ca$hfl00d (navigation, menus, alertes et F6).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_MAINWINDOW_H
#define CASHFLOOD_VIEWS_MAINWINDOW_H

#include <QMainWindow>

class AppContext;
class QListWidget;
class QStackedWidget;
class ThemeManager;

/**
 * @brief Orchestre les 8 vues principales, la barre de menus, la barre d'état,
 *        les alertes de dépassement budgétaire et la réinitialisation complète (F6).
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(AppContext &context, QWidget *parent = nullptr);

private slots:
    void showBudgetAlert(int budgetId);
    void onResetRequested();
    void onLoadDemoRequested();
    void updateStatusBar();

private:
    void setupNavigation();
    void setupMenus();

    AppContext &m_context;
    ThemeManager *m_themeManager = nullptr;
    QListWidget *m_navList = nullptr;
    QStackedWidget *m_stack = nullptr;
};

#endif // CASHFLOOD_VIEWS_MAINWINDOW_H
