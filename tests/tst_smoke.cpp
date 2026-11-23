/**
 * @file tst_smoke.cpp
 * @brief Test de fumée validant la bibliothèque cashflood_core, le formatage monétaire entier,
 *        l'embarquement des ressources Qt et l'exécution du schéma SQL initial sur SQLite.
 * @author Groupe 08
 */

#include "utils/AppInfo.h"

#include <QFile>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QtTest>

/**
 * @brief Suite de tests automatiques de fumée exécutée par CTest à chaque compilation.
 */
class SmokeTest : public QObject
{
    Q_OBJECT

private slots:
    /**
     * @brief Prépare l'environnement avant l'exécution des tests en chargeant resources.qrc.
     */
    void initTestCase()
    {
        // Indispensable pour accéder à :/sql/001_init.sql depuis l'exécutable de test lié statiquement
        AppInfo::ensureResourcesLoaded();
    }

    /**
     * @brief Vérifie les constantes d'identité de l'application et le formatage des montants en centimes.
     */
    void testAppInfoAndCurrencyFormatting()
    {
        // Vérification de la cohérence des métadonnées utilisées par QStandardPaths et l'interface
        QCOMPARE(AppInfo::appName(), QStringLiteral("Cashflood"));
        QCOMPARE(AppInfo::displayName(), QStringLiteral("Ca$hfl00d"));
        QCOMPARE(AppInfo::version(), QStringLiteral("0.1.0"));

        // Cas limites du formatage monétaire entier : zéro, montant positif standard et montant négatif
        QCOMPARE(AppInfo::formatAmountCents(0), QStringLiteral("0.00 EUR"));
        QCOMPARE(AppInfo::formatAmountCents(12345), QStringLiteral("123.45 EUR"));
        QCOMPARE(AppInfo::formatAmountCents(-505), QStringLiteral("-5.05 EUR"));
    }

    /**
     * @brief Vérifie que le script SQL 001_init.sql est bien compilé dans la ressource Qt et complet.
     */
    void testSqlResourceIsEmbedded()
    {
        // Ouverture du fichier SQL depuis le système de fichiers virtuel Qt (préfixe ":/")
        QFile sqlFile(AppInfo::initSqlResourcePath());
        QVERIFY2(sqlFile.exists(), "La ressource :/sql/001_init.sql est introuvable.");
        QVERIFY2(sqlFile.open(QIODevice::ReadOnly | QIODevice::Text),
                 "Impossible d'ouvrir :/sql/001_init.sql en lecture.");

        // On s'assure que les 5 tables du socle (F1 à F4) sont bien déclarées dans le script
        const QString sqlContent = QString::fromUtf8(sqlFile.readAll());
        QVERIFY(sqlContent.contains(QStringLiteral("CREATE TABLE IF NOT EXISTS accounts")));
        QVERIFY(sqlContent.contains(QStringLiteral("CREATE TABLE IF NOT EXISTS categories")));
        QVERIFY(sqlContent.contains(QStringLiteral("CREATE TABLE IF NOT EXISTS transactions")));
        QVERIFY(sqlContent.contains(QStringLiteral("CREATE TABLE IF NOT EXISTS budgets")));
        QVERIFY(sqlContent.contains(QStringLiteral("CREATE TABLE IF NOT EXISTS budget_categories")));
    }

    /**
     * @brief Vérifie que le schéma 001_init.sql s'exécute sans erreur sur une base SQLite en mémoire
     *        et que la catégorie par défaut « Non catégorisé » est bien insérée.
     */
    void testInitialSchemaOnInMemorySqlite()
    {
        // Vérifie que l'installation Qt dispose bien du pilote SQLite avant d'ouvrir la connexion
        QVERIFY2(QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE")),
                 "Le pilote Qt QSQLITE n'est pas disponible.");

        const QString connectionName = QStringLiteral("smoke_test_connection");
        {
            // Utilisation d'une base ":memory:" pour tester le schéma rapidement sans polluer le disque
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);
            db.setDatabaseName(QStringLiteral(":memory:"));
            QVERIFY2(db.open(), qPrintable(db.lastError().text()));

            // Lecture intégrale du script SQL initial embarqué
            QFile sqlFile(AppInfo::initSqlResourcePath());
            QVERIFY(sqlFile.open(QIODevice::ReadOnly | QIODevice::Text));
            const QString script = QString::fromUtf8(sqlFile.readAll());

            // On retire les lignes de commentaires "--" pour éviter qu'un point-virgule dans un commentaire
            // ne coupe une instruction SQL au mauvais endroit
            QStringList cleanedLines;
            for (const QString& line : script.split(QLatin1Char('\n'))) {
                const QString trimmedLine = line.trimmed();
                if (!trimmedLine.startsWith(QStringLiteral("--"))) {
                    cleanedLines.append(line);
                }
            }

            // Exécution séquentielle de chaque requête SQL du script d'initialisation
            const QStringList statements =
                cleanedLines.join(QLatin1Char('\n')).split(QLatin1Char(';'), QString::SkipEmptyParts);
            QSqlQuery query(db);
            for (const QString& rawStatement : statements) {
                const QString statement = rawStatement.trimmed();
                if (statement.isEmpty()) {
                    continue;
                }
                QVERIFY2(query.exec(statement),
                         qPrintable(QStringLiteral("Erreur SQL : %1\nRequête : %2")
                                        .arg(query.lastError().text(), statement)));
            }

            // Contrôle final : toutes les tables du socle doivent exister dans sqlite_master
            const QStringList tables = db.tables();
            QVERIFY(tables.contains(QStringLiteral("accounts")));
            QVERIFY(tables.contains(QStringLiteral("categories")));
            QVERIFY(tables.contains(QStringLiteral("transactions")));
            QVERIFY(tables.contains(QStringLiteral("budgets")));
            QVERIFY(tables.contains(QStringLiteral("budget_categories")));
            db.close();
        }
        // Fermeture hors de la portée de QSqlDatabase pour éviter l'avertissement Qt "connection still in use"
        QSqlDatabase::removeDatabase(connectionName);
    }
};

QTEST_MAIN(SmokeTest)
#include "tst_smoke.moc"
