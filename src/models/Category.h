/**
 * @file Category.h
 * @brief Structure de données représentant une catégorie de transactions (F3).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_MODELS_CATEGORY_H
#define CASHFLOOD_MODELS_CATEGORY_H

#include "models/Enums.h"

#include <QString>

/**
 * @brief Décrit une catégorie permettant de classer les revenus et les dépenses.
 *        Une catégorie système « Non catégorisé » (type Both) est toujours conservée en base.
 */
struct Category
{
    int id = 0;                             ///< Identifiant SQLite (0 avant insertion)
    QString name;                           ///< Nom unique de la catégorie
    CategoryKind kind = CategoryKind::Both; ///< Sens autorisé (Income, Expense ou Both)
    QString color;                          ///< Code couleur hexadécimal (#RRGGBB)
    QString icon;                           ///< Nom de l'icône associée dans l'interface
};

#endif // CASHFLOOD_MODELS_CATEGORY_H
