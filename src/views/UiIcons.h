/**
 * @file UiIcons.h
 * @brief Générateur d'icônes vectorielles minimalistes dessinées via QPainter (sans dépendance externe).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_UIICONS_H
#define CASHFLOOD_VIEWS_UIICONS_H

#include <QColor>
#include <QIcon>

/**
 * @brief Produit des icônes nettes (anti-aliasing, trait 1.8px) adaptées aux thèmes clair et sombre.
 */
class UiIcons
{
public:
    enum class Kind
    {
        Dashboard,
        Transactions,
        Accounts,
        Categories,
        Budgets,
        Recurring,
        Charts,
        Stocks,
        Sun,
        Moon,
        Plus,
        Edit,
        Trash,
        ArrowUp,
        ArrowDown,
        Play,
        Pause,
        Stop,
        Prev,
        Next,
        Volume,
        VolumeMuted,
        MusicNote,
        Folder,
        Globe,
        Video,
        ChevronDown,
        ChevronUp,
        Debts,
        Settings,
        Close,
        Expand,
        Rewind10,
        Forward10,
        Playlist,
        Eye,
        EyeOff,
        Lock,
        Search,
        Calendar,
        Simulator,
        Document,
        Transfer
    };

    static QIcon icon(Kind kind, const QColor &color, int size = 20);
};

#endif // CASHFLOOD_VIEWS_UIICONS_H
