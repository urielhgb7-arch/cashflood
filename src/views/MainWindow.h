/**
 * @file MainWindow.h
 * @brief Fenêtre principale de Ca$hfl00d : sidebar moderne, bascule clair/sombre en 1 clic, menus et alertes.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_MAINWINDOW_H
#define CASHFLOOD_VIEWS_MAINWINDOW_H

#include "models/Enums.h"

#include <QMainWindow>

class AppContext;
class QLabel;
class QListWidget;
class QPushButton;
class QStackedWidget;
class ThemeManager;

/**
 * @brief Orchestre les 8 vues principales, la barre latérale brandée, le sélecteur de thème
 *        en un clic, les menus, la barre d'état, les alertes budgétaires et la réinitialisation (F6).
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(AppContext &context, QWidget *parent = nullptr);

public slots:
    void navigateToPage(int index);

private slots:
    void onQuickAddTransaction();
    void showBudgetAlert(int budgetId);
    void onResetRequested();
    void onLoadDemoRequested();
    void updateStatusAndBalance();
    void updateThemeChrome(ThemeMode mode);

private:
    void setupNavigation();
    void setupMenus();

    AppContext &m_context;
    ThemeManager *m_themeManager = nullptr;
    QListWidget *m_navList = nullptr;
    QStackedWidget *m_stack = nullptr;
    QLabel *m_sidebarBalanceValue = nullptr;
    QPushButton *m_themeToggleBtn = nullptr;
};

#endif // CASHFLOOD_VIEWS_MAINWINDOW_H
