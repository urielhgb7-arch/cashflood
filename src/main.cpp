/**
 * @file main.cpp
 * @brief Point d'entrée principal de l'application Ca$hfl00d (socle + V3).
 * @author Groupe 08
 */

#include "services/AppContext.h"
#include "services/RecurrenceService.h"
#include "services/SettingsService.h"
#include "services/TransferService.h"
#include "utils/AppInfo.h"
#include "views/MainWindow.h"
#include "views/PinLockDialog.h"
#include "views/ThemeManager.h"

#include <QApplication>
#include <QIcon>
#include <QMessageBox>

/**
 * @brief Initialise Qt, le contexte applicatif SQLite, vérifie le code PIN éventuel,
 *        génère les échéances récurrentes dues puis ouvre MainWindow.
 */
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    AppInfo::ensureResourcesLoaded();
    ThemeManager::ensureFontsLoaded();

    QCoreApplication::setApplicationName(AppInfo::appName());
    QCoreApplication::setApplicationVersion(AppInfo::version());
    QCoreApplication::setOrganizationName(AppInfo::organizationName());
    app.setWindowIcon(AppInfo::appIcon());

    AppContext context;
    if (!context.initialize()) {
        QMessageBox::critical(
            nullptr,
            AppInfo::displayName(),
            QStringLiteral("Impossible d'initialiser la base de données :\n%1")
                .arg(context.lastError()));
        return 1;
    }

    if (context.settings().hasPinLock()) {
        PinLockDialog pinDlg(context.settings(), PinLockDialog::Mode::Unlock);
        if (pinDlg.exec() != QDialog::Accepted) {
            return 0;
        }
    }

    if (context.settings().autoGenerateOnStartup()) {
        context.recurrences().generateDue(QDate::currentDate());
        context.transfers().generateDue(QDate::currentDate());
    }

    MainWindow window(context);
    window.show();
    return app.exec();
}
