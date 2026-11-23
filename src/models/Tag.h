/**
 * @file Tag.h
 * @brief Structure de données représentant une étiquette colorée assignable aux transactions (B4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_MODELS_TAG_H
#define CASHFLOOD_MODELS_TAG_H

#include <QString>

/**
 * @brief Décrit une étiquette transversale permettant de regrouper des transactions
 *        indépendamment de leur catégorie principale.
 */
struct Tag
{
    int id = 0;    ///< Identifiant SQLite (0 avant insertion)
    QString name;  ///< Nom unique de l'étiquette
    QString color; ///< Code couleur hexadécimal (#RRGGBB)
};

#endif // CASHFLOOD_MODELS_TAG_H
