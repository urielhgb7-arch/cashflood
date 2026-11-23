/**
 * @file ImportResult.h
 * @brief Compte-rendu détaillé d'une opération d'import CSV ou JSON (B3).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_MODELS_IMPORTRESULT_H
#define CASHFLOOD_MODELS_IMPORTRESULT_H

#include <QStringList>

/**
 * @brief Indique le nombre de lignes importées, ignorées et les messages d'erreur rencontrés.
 */
struct ImportResult
{
    int imported = 0;   ///< Nombre de transactions effectivement insérées en base
    int skipped = 0;    ///< Nombre de lignes ou d'objets ignorés pour cause d'erreur
    QStringList errors; ///< Messages explicatifs en français associés aux éléments rejetés
};

#endif // CASHFLOOD_MODELS_IMPORTRESULT_H
