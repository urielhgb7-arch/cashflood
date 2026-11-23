/**
 * @file main.cpp
 * @brief Point d'entrée de l'application Ca$hfl00d (fenêtre provisoire de validation du socle).
 * @author Groupe 08
 */

#include "utils/AppInfo.h"

#include <QApplication>
#include <QFile>
#include <QLabel>
#include <QMainWindow>
#include <QSqlDatabase>
#include <QVBoxLayout>
#include <QWidget>

/**
 * @brief Initialise l'environnement Qt, vérifie la présence de SQLite et du schéma SQL embarqué,
 *        puis ouvre la fenêtre provisoire en attendant l'intégration de MainWindow.
 * @param argc Nombre d'arguments passés en ligne de commande.
 * @param argv Tableau des arguments passés en ligne de commande.
 * @return Code de retour de la boucle d'événements Qt (0 en cas de fermeture normale).
 */
int main(int argc, char* argv[])
{
    // Démarrage du moteur graphique Qt Widgets et activation des ressources de cashflood_core
    QApplication app(argc, argv);
    AppInfo::ensureResourcesLoaded();

    // Configuration de l'identité de l'application pour que QStandardPaths pointe vers le bon dossier local
    QCoreApplication::setApplicationName(AppInfo::appName());
    QCoreApplication::setApplicationVersion(AppInfo::version());
    QCoreApplication::setOrganizationName(AppInfo::organizationName());

    // Fenêtre provisoire permettant aux 4 membres de valider leur kit Qt Creator dès le premier jour
    QMainWindow window;
    window.setWindowTitle(QStringLiteral("%1 — v%2")
                              .arg(AppInfo::displayName(), AppInfo::version()));
    window.setMinimumSize(860, 540);

    // Création du conteneur central parenté à la fenêtre pour que Qt gère automatiquement sa mémoire
    QWidget* centralWidget = new QWidget(&window);
    QVBoxLayout* layout = new QVBoxLayout(centralWidget);
    layout->setContentsMargins(32, 32, 32, 32);
    layout->setSpacing(12);

    // Diagnostic au lancement : on vérifie que le plugin SQLite et le script 001_init.sql sont bien présents
    const bool sqliteReady = QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE"));
    const bool schemaReady = QFile::exists(AppInfo::initSqlResourcePath());

    // En-tête visuel de la fenêtre d'accueil provisoire
    QLabel* titleLabel = new QLabel(
        QStringLiteral("<h1>%1</h1><p>Gestion financière personnelle — Groupe 08</p>")
            .arg(AppInfo::displayName()),
        centralWidget);
    titleLabel->setAlignment(Qt::AlignCenter);

    // Résumé de santé technique affiché à l'écran pour confirmer que le build fonctionne
    QLabel* statusLabel = new QLabel(
        QStringLiteral(
            "<p><b>Version :</b> %1<br/>"
            "<b>Pilote QSQLITE :</b> %2<br/>"
            "<b>Schéma SQL embarqué (001_init.sql) :</b> %3<br/>"
            "<b>Exemple de formatage centimes :</b> %4</p>")
            .arg(AppInfo::version(),
                 sqliteReady ? QStringLiteral("Disponible") : QStringLiteral("Manquant"),
                 schemaReady ? QStringLiteral("Chargé") : QStringLiteral("Introuvable"),
                 AppInfo::formatAmountCents(125000)),
        centralWidget);
    statusLabel->setAlignment(Qt::AlignCenter);

    // Centrage vertical des deux blocs d'information grâce aux ressorts (stretch) haut et bas
    layout->addStretch();
    layout->addWidget(titleLabel);
    layout->addWidget(statusLabel);
    layout->addStretch();

    // Affichage de la fenêtre et entrée dans la boucle d'événements principale
    window.setCentralWidget(centralWidget);
    window.show();
    return app.exec();
}
