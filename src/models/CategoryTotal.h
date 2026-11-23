/**
 * @file CategoryTotal.h
 * @brief Agrégat des montants par catégorie pour les graphiques et rapports (B2, B6).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_MODELS_CATEGORYTOTAL_H
#define CASHFLOOD_MODELS_CATEGORYTOTAL_H

#include <QString>
#include <QtGlobal>

/**
 * @brief Résume le total cumulé d'une catégorie sur une période donnée.
 */
struct CategoryTotal
{
    int categoryId = 0;   ///< Identifiant de la catégorie agrégée
    QString categoryName; ///< Nom affiché de la catégorie
    QString color;        ///< Couleur hexadécimale associée pour les graphiques
    qint64 total = 0;     ///< Somme entière des montants sur la période
};

#endif // CASHFLOOD_MODELS_CATEGORYTOTAL_H
