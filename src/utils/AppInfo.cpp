/**
 * @file AppInfo.cpp
 * @brief Implémentation des métadonnées de l'application et du formatage monétaire entier.
 * @author Groupe 08
 */

#include "utils/AppInfo.h"

#include <QPixmap>

/**
 * @brief Enregistre la table des ressources Qt compilées depuis resources/resources.qrc.
 *        La macro Q_INIT_RESOURCE doit obligatoirement être appelée hors de tout namespace C++.
 */
static void initCashfloodResources()
{
    // Enregistrement explicite pour que :/sql/001_init.sql soit visible depuis un .a / .lib statique
    Q_INIT_RESOURCE(resources);
}

/**
 * @brief Point d'entrée public pour garantir que les ressources Qt du cœur sont actives.
 */
void AppInfo::ensureResourcesLoaded()
{
    // Délègue à la fonction globale afin de respecter la contrainte de portée de Q_INIT_RESOURCE
    initCashfloodResources();
}

/**
 * @brief Retourne l'icône multi-résolutions de Ca$hfl00d (Double Cascade) pour toutes les surfaces OS.
 */
QIcon AppInfo::appIcon()
{
    ensureResourcesLoaded();
    QIcon ico;
    const QPixmap base(QStringLiteral(":/icons/app_icon.png"));
    if (base.isNull()) {
        return ico;
    }
    static const int kSizes[] = {16, 20, 24, 32, 48, 64, 128, 256};
    for (int sz : kSizes) {
        ico.addPixmap(base.scaled(sz, sz, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    return ico;
}

/**
 * @brief Fournit un nom de dossier sûr pour QStandardPaths::AppDataLocation.
 * @return "Cashflood" (sans le caractère '$' qui peut gêner certains outils système).
 */
QString AppInfo::appName()
{
    // On évite le '$' dans les chemins de fichiers locaux de la base SQLite
    return QStringLiteral("Cashflood");
}

/**
 * @brief Fournit le titre visuel officiel du projet pour l'interface utilisateur.
 * @return "Ca$hfl00d".
 */
QString AppInfo::displayName()
{
    // Nom affiché à l'utilisateur dans la fenêtre principale et les boîtes de dialogue
    return QStringLiteral("Ca$hfl00d");
}

/**
 * @brief Fournit la version de l'application.
 * @return "0.1.0".
 */
QString AppInfo::version()
{
    // Doit rester synchronisé avec la directive project(Cashflood VERSION 0.1.0) de CMake
    return QStringLiteral("0.1.0");
}

/**
 * @brief Fournit l'identifiant du groupe pour le stockage des préférences Qt.
 * @return "Groupe_08".
 */
QString AppInfo::organizationName()
{
    // Permet à Qt de ranger la base locale dans un sous-dossier dédié au Groupe 08
    return QStringLiteral("Groupe_08");
}

/**
 * @brief Fournit l'URI interne du premier script de migration SQL.
 * @return ":/sql/001_init.sql".
 */
QString AppInfo::initSqlResourcePath()
{
    // Chemin virtuel défini dans resources/resources.qrc pour initialiser SQLite sans fichier externe
    return QStringLiteral(":/sql/001_init.sql");
}

QString AppInfo::extensionsSqlResourcePath()
{
    // Chemin virtuel de la migration 002 (étiquettes, récurrences, paramètres)
    return QStringLiteral(":/sql/002_extensions.sql");
}

QString AppInfo::debtsSqlResourcePath()
{
    // Chemin virtuel de la migration 003 (dettes et créances)
    return QStringLiteral(":/sql/003_debts.sql");
}

QString AppInfo::transfersSqlResourcePath()
{
    // Chemin virtuel de la migration 004 (virements et transferts automatiques)
    return QStringLiteral(":/sql/004_transfers.sql");
}

QString AppInfo::demoDataSqlResourcePath()
{
    // Chemin virtuel du jeu de données fictives de démonstration
    return QStringLiteral(":/sql/demo_data.sql");
}

QString AppInfo::formatAmount(qint64 amount, const QString& currency)
{
    // Travail strictement en entiers : séparation manuelle par groupes de 3 chiffres pour lisibilité
    const bool isNegative = (amount < 0);
    const QString digits = QString::number(isNegative ? -amount : amount);

    QString grouped;
    grouped.reserve(digits.size() + digits.size() / 3 + 1);
    const int len = digits.size();
    for (int i = 0; i < len; ++i) {
        if (i > 0 && ((len - i) % 3 == 0)) {
            grouped.append(QLatin1Char(' '));
        }
        grouped.append(digits.at(i));
    }

    const QString signedValue = isNegative ? (QStringLiteral("-") + grouped) : grouped;
    const QString cleanedCurrency = currency.trimmed();
    if (cleanedCurrency.isEmpty()) {
        return signedValue;
    }
    return QStringLiteral("%1 %2").arg(signedValue, cleanedCurrency);
}

/**
 * @brief Formate un montant stocké en centimes (qint64) sans jamais passer par un double.
 * @param amountCents Montant en plus petite unité monétaire.
 * @param currencySymbol Symbole ou code devise à suffixer.
 * @return Texte formaté prêt à être affiché dans une vue ou un tableau Qt.
 */
QString AppInfo::formatAmountCents(qint64 amountCents, const QString& currencySymbol)
{
    // On isole le signe dès le départ pour éviter qu'un modulo négatif produise "12.-50"
    const bool isNegative = (amountCents < 0);
    const qint64 absoluteCents = isNegative ? -amountCents : amountCents;

    // Découpage arithmétique entier : les unités principales d'un côté, les 2 chiffres de centimes de l'autre
    const qint64 majorUnits = absoluteCents / 100;
    const qint64 minorUnits = absoluteCents % 100;

    // On force un remplissage sur 2 chiffres avec '0' pour que 5 centimes s'affichent ".05" et non ".5"
    const QString signPrefix = isNegative ? QStringLiteral("-") : QString();
    const QString formattedNumber = QStringLiteral("%1%2.%3")
                                        .arg(signPrefix)
                                        .arg(majorUnits)
                                        .arg(minorUnits, 2, 10, QLatin1Char('0'));

    // Si l'appelant ne souhaite pas afficher de devise, on renvoie uniquement le nombre formaté
    const QString cleanedCurrency = currencySymbol.trimmed();
    if (cleanedCurrency.isEmpty()) {
        return formattedNumber;
    }

    // Ajout de la devise séparée par une espace pour l'affichage dans les vues Qt
    return QStringLiteral("%1 %2").arg(formattedNumber, cleanedCurrency);
}
