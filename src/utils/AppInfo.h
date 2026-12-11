/**
 * @file AppInfo.h
 * @brief Informations générales de l'application et utilitaires de formatage monétaire.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_UTILS_APPINFO_H
#define CASHFLOOD_UTILS_APPINFO_H

#include <QIcon>
#include <QString>
#include <QtGlobal>

/**
 * @brief Regroupe les constantes d'identité de l'application et le formatage des montants
 *        exprimés en plus petite unité monétaire (entiers), partagés par toutes les couches.
 */
class AppInfo
{
public:
    /**
     * @brief Charge explicitement les ressources Qt (resources.qrc) embarquées dans cashflood_core.
     *        Ne échoue jamais ; indispensable quand le cœur est lié sous forme de bibliothèque statique.
     */
    static void ensureResourcesLoaded();

    /**
     * @brief Construit l'icône applicative multi-tailles (16 à 256 px) depuis :/icons/app_icon.png.
     * @return QIcon prêt pour fenêtres, barre des tâches, zone de notification et alertes Windows.
     */
    static QIcon appIcon();

    /**
     * @brief Renvoie l'identifiant technique de l'application pour les dossiers système (QStandardPaths).
     * @return Nom technique sans caractère spécial ("Cashflood") pour éviter tout bug de chemin OS.
     */
    static QString appName();

    /**
     * @brief Renvoie le nom commercial affiché dans les barres de titre et l'interface.
     * @return Nom stylisé du projet ("Ca$hfl00d").
     */
    static QString displayName();

    /**
     * @brief Renvoie le numéro de version courant de l'application.
     * @return Version sémantique ("0.1.0") alignée sur le CMakeLists.txt racine.
     */
    static QString version();

    /**
     * @brief Renvoie le nom de l'équipe utilisé pour isoler la configuration et la base locale.
     * @return Identifiant du groupe ("Groupe_08").
     */
    static QString organizationName();

    /**
     * @brief Renvoie le chemin virtuel Qt du script SQL de création du schéma initial.
     * @return Chemin de ressource Qt (":/sql/001_init.sql").
     */
    static QString initSqlResourcePath();

    /**
     * @brief Renvoie le chemin virtuel Qt de la migration SQL des extensions (B1, B4, B5).
     * @return Chemin de ressource Qt (":/sql/002_extensions.sql").
     */
    static QString extensionsSqlResourcePath();

    /**
     * @brief Renvoie le chemin virtuel Qt de la migration SQL des dettes et créances.
     * @return Chemin de ressource Qt (":/sql/003_debts.sql").
     */
    static QString debtsSqlResourcePath();

    /**
     * @brief Renvoie le chemin virtuel Qt de la migration SQL des virements et transferts automatiques.
     * @return Chemin de ressource Qt (":/sql/004_transfers.sql").
     */
    static QString transfersSqlResourcePath();

    /**
     * @brief Renvoie le chemin virtuel Qt du script SQL de données de démonstration.
     * @return Chemin de ressource Qt (":/sql/demo_data.sql").
     */
    static QString demoDataSqlResourcePath();

    /**
     * @brief Formate un montant entier (ex. XOF sans décimales) avec séparateurs de milliers.
     * @param amount Montant entier (positif, nul ou négatif).
     * @param currency Code devise affiché (par défaut "XOF" ; omis s'il est vide).
     * @return Chaîne lisible (ex. "125 000 XOF" ou "-15 000 XOF").
     */
    static QString formatAmount(qint64 amount,
                                const QString& currency = QStringLiteral("XOF"));

    /**
     * @brief Convertit un montant entier (en centimes / plus petite unité) en texte lisible.
     *        On travaille exclusivement en entiers 64 bits pour éliminer les erreurs d'arrondi flottant.
     * @param amountCents Montant en centimes (positif, nul ou négatif).
     * @param currencySymbol Code ou symbole de la devise (par défaut "EUR" ; ignoré s'il est vide).
     * @return Chaîne formatée avec deux décimales (ex. "123.45 EUR" ou "-5.05 EUR").
     */
    static QString formatAmountCents(qint64 amountCents,
                                     const QString& currencySymbol = QStringLiteral("EUR"));
};

#endif // CASHFLOOD_UTILS_APPINFO_H
