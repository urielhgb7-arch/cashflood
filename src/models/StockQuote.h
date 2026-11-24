/**
 * @file StockQuote.h
 * @brief Cotation boursière OHLC et horizons temporels pour le suivi des valeurs (B7).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_MODELS_STOCKQUOTE_H
#define CASHFLOOD_MODELS_STOCKQUOTE_H

#include <QDate>
#include <QDateTime>
#include <QString>

/**
 * @brief Horizons chronologiques disponibles dans la vue boursière.
 */
enum class StockTimeframe
{
    Hour1,   ///< Dernière heure (intervalle 1 min)
    Hours24, ///< Dernières 24 heures / séance (intervalle 5 min)
    Week1,   ///< 1 semaine (intervalle 15 min)
    Days14,  ///< 14 jours (intervalle 1 h)
    Days30,  ///< 30 jours (intervalle 1 jour)
    Year1,   ///< 1 an (intervalle 1 jour)
    Years5,  ///< 5 ans (intervalle 1 semaine)
    Max      ///< Durée maximale disponible (intervalle 1 mois)
};

/**
 * @brief Mode de rendu du graphique boursier.
 */
enum class StockChartStyle
{
    Line,        ///< Courbe simple épurée avec remplissage doux
    Candlestick  ///< Chandeliers japonais OHLC (bougies haussières/baissières)
};

/**
 * @brief Représente une bougie / cotation boursière OHLC à un instant donné.
 *        Les cours de marché externes sont exprimés en double selon les flux financiers standards.
 */
struct StockQuote
{
    QString symbol;       ///< Symbole boursier (ex. "AAPL", "MSFT")
    QDate date;           ///< Date de la séance (conservée pour compatibilité tabulaire)
    QDateTime timestamp;  ///< Horodatage complet (utile pour l'intraday 1h / 24h / 1 sem)
    double open = 0.0;    ///< Cours d'ouverture
    double high = 0.0;    ///< Plus haut de la période
    double low = 0.0;     ///< Plus bas de la période
    double close = 0.0;   ///< Cours de clôture
};

#endif // CASHFLOOD_MODELS_STOCKQUOTE_H
