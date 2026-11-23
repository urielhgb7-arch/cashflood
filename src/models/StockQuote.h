/**
 * @file StockQuote.h
 * @brief Cotation boursière journalière pour le suivi des valeurs (B7).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_MODELS_STOCKQUOTE_H
#define CASHFLOOD_MODELS_STOCKQUOTE_H

#include <QDate>
#include <QString>

/**
 * @brief Représente un cours de clôture d'une action boursière à une date donnée.
 *        Contrairement aux transactions internes en entiers, les cours de marché externes
 *        sont exprimés en double selon les flux boursiers standards.
 */
struct StockQuote
{
    QString symbol;      ///< Symbole boursier (ex. "AAPL", "MSFT")
    QDate date;          ///< Date de la séance boursière
    double close = 0.0;  ///< Cours de clôture de la séance
};

#endif // CASHFLOOD_MODELS_STOCKQUOTE_H
