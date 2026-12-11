/**
 * @file UiIcons.cpp
 * @brief Implémentation des icônes vectorielles QPainter pour une interface cohérente et nette.
 * @author Groupe 08
 */

#include "views/UiIcons.h"

#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>

QIcon UiIcons::icon(Kind kind, const QColor &color, int size)
{
    QPixmap pix(size, size);
    pix.fill(Qt::transparent);

    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing, true);

    QPen pen(color, size * 0.095, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    // Coordonnées normalisées sur une grille 24x24
    const qreal s = size / 24.0;
    p.scale(s, s);

    switch (kind) {
    case Kind::Dashboard:
        p.drawRoundedRect(QRectF(3, 3, 7.5, 7.5), 1.8, 1.8);
        p.drawRoundedRect(QRectF(13.5, 3, 7.5, 7.5), 1.8, 1.8);
        p.drawRoundedRect(QRectF(3, 13.5, 7.5, 7.5), 1.8, 1.8);
        p.drawRoundedRect(QRectF(13.5, 13.5, 7.5, 7.5), 1.8, 1.8);
        break;
    case Kind::Transactions:
        p.drawLine(QPointF(4, 8), QPointF(20, 8));
        p.drawLine(QPointF(16, 4), QPointF(20, 8));
        p.drawLine(QPointF(16, 12), QPointF(20, 8));
        p.drawLine(QPointF(20, 16), QPointF(4, 16));
        p.drawLine(QPointF(8, 12), QPointF(4, 16));
        p.drawLine(QPointF(8, 20), QPointF(4, 16));
        break;
    case Kind::Accounts:
        p.drawRoundedRect(QRectF(3, 5, 18, 14), 2.5, 2.5);
        p.drawLine(QPointF(3, 10), QPointF(21, 10));
        p.drawLine(QPointF(7, 15), QPointF(11, 15));
        break;
    case Kind::Categories: {
        QPainterPath path;
        path.moveTo(4, 4);
        path.lineTo(12, 4);
        path.lineTo(20, 12);
        path.lineTo(12, 20);
        path.lineTo(4, 12);
        path.closeSubpath();
        p.drawPath(path);
        p.setBrush(color);
        p.drawEllipse(QPointF(8.5, 8.5), 1.2, 1.2);
        break;
    }
    case Kind::Budgets:
        p.drawArc(QRectF(4, 4, 16, 16), 0, 180 * 16);
        p.drawLine(QPointF(12, 14), QPointF(16.5, 9.5));
        p.drawLine(QPointF(4, 18), QPointF(20, 18));
        break;
    case Kind::Recurring:
        p.drawArc(QRectF(4, 4, 16, 16), 30 * 16, 260 * 16);
        p.drawLine(QPointF(17, 4), QPointF(20, 7));
        p.drawLine(QPointF(20, 7), QPointF(16, 9));
        break;
    case Kind::Charts:
        p.drawLine(QPointF(4, 19), QPointF(20, 19));
        p.drawRoundedRect(QRectF(6, 12, 3, 7), 1, 1);
        p.drawRoundedRect(QRectF(11, 7, 3, 12), 1, 1);
        p.drawRoundedRect(QRectF(16, 10, 3, 9), 1, 1);
        break;
    case Kind::Stocks: {
        QPainterPath line;
        line.moveTo(3, 16);
        line.lineTo(8, 11);
        line.lineTo(12.5, 14);
        line.lineTo(20, 6);
        p.drawPath(line);
        p.drawLine(QPointF(15, 6), QPointF(20, 6));
        p.drawLine(QPointF(20, 6), QPointF(20, 11));
        break;
    }
    case Kind::Sun:
        p.drawEllipse(QPointF(12, 12), 4.2, 4.2);
        p.drawLine(QPointF(12, 2.5), QPointF(12, 5));
        p.drawLine(QPointF(12, 19), QPointF(12, 21.5));
        p.drawLine(QPointF(2.5, 12), QPointF(5, 12));
        p.drawLine(QPointF(19, 12), QPointF(21.5, 12));
        p.drawLine(QPointF(5.3, 5.3), QPointF(7.1, 7.1));
        p.drawLine(QPointF(16.9, 16.9), QPointF(18.7, 18.7));
        p.drawLine(QPointF(18.7, 5.3), QPointF(16.9, 7.1));
        p.drawLine(QPointF(7.1, 16.9), QPointF(5.3, 18.7));
        break;
    case Kind::Moon: {
        QPainterPath moon;
        moon.moveTo(19, 14.5);
        moon.cubicTo(17.5, 17.8, 14.2, 20, 10.5, 20);
        moon.cubicTo(6, 20, 3.5, 16.5, 3.5, 12.2);
        moon.cubicTo(3.5, 8.2, 6.2, 4.8, 10.2, 4);
        moon.cubicTo(8.5, 7.5, 9.8, 12, 13.5, 14);
        moon.cubicTo(15.5, 15, 17.5, 15, 19, 14.5);
        p.drawPath(moon);
        break;
    }
    case Kind::Plus:
        p.drawLine(QPointF(12, 5), QPointF(12, 19));
        p.drawLine(QPointF(5, 12), QPointF(19, 12));
        break;
    case Kind::Edit: {
        QPainterPath penPath;
        penPath.moveTo(4, 20);
        penPath.lineTo(8, 19);
        penPath.lineTo(19, 8);
        penPath.lineTo(16, 5);
        penPath.lineTo(5, 16);
        penPath.closeSubpath();
        p.drawPath(penPath);
        break;
    }
    case Kind::Trash:
        p.drawLine(QPointF(4, 7), QPointF(20, 7));
        p.drawLine(QPointF(9, 4), QPointF(15, 4));
        p.drawRoundedRect(QRectF(6, 7, 12, 13), 1.5, 1.5);
        p.drawLine(QPointF(10, 11), QPointF(10, 16));
        p.drawLine(QPointF(14, 11), QPointF(14, 16));
        break;
    case Kind::ArrowUp:
        p.drawLine(QPointF(12, 19), QPointF(12, 5));
        p.drawLine(QPointF(7, 10), QPointF(12, 5));
        p.drawLine(QPointF(17, 10), QPointF(12, 5));
        break;
    case Kind::ArrowDown:
        p.drawLine(QPointF(12, 5), QPointF(12, 19));
        p.drawLine(QPointF(7, 14), QPointF(12, 19));
        p.drawLine(QPointF(17, 14), QPointF(12, 19));
        break;
    case Kind::Play: {
        QPainterPath tri;
        tri.moveTo(8, 5.5);
        tri.lineTo(18.5, 12);
        tri.lineTo(8, 18.5);
        tri.closeSubpath();
        p.setBrush(color);
        p.setPen(Qt::NoPen);
        p.drawPath(tri);
        break;
    }
    case Kind::Pause:
        p.setBrush(color);
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(QRectF(7, 5.5, 3.6, 13), 1.0, 1.0);
        p.drawRoundedRect(QRectF(13.4, 5.5, 3.6, 13), 1.0, 1.0);
        break;
    case Kind::Stop:
        p.setBrush(color);
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(QRectF(6.5, 6.5, 11, 11), 2.0, 2.0);
        break;
    case Kind::Prev: {
        p.setBrush(color);
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(QRectF(5, 6, 2.2, 12), 0.8, 0.8);
        QPainterPath tri;
        tri.moveTo(18, 6);
        tri.lineTo(9.2, 12);
        tri.lineTo(18, 18);
        tri.closeSubpath();
        p.drawPath(tri);
        break;
    }
    case Kind::Next: {
        p.setBrush(color);
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(QRectF(16.8, 6, 2.2, 12), 0.8, 0.8);
        QPainterPath tri;
        tri.moveTo(6, 6);
        tri.lineTo(14.8, 12);
        tri.lineTo(6, 18);
        tri.closeSubpath();
        p.drawPath(tri);
        break;
    }
    case Kind::Volume: {
        QPainterPath spk;
        spk.moveTo(4, 9.5);
        spk.lineTo(8, 9.5);
        spk.lineTo(13, 5.5);
        spk.lineTo(13, 18.5);
        spk.lineTo(8, 14.5);
        spk.lineTo(4, 14.5);
        spk.closeSubpath();
        p.setBrush(color);
        p.drawPath(spk);
        p.setBrush(Qt::NoBrush);
        p.drawArc(QRectF(13.5, 8.2, 4.5, 7.6), -45 * 16, 90 * 16);
        p.drawArc(QRectF(14.8, 5.5, 6.2, 13.0), -45 * 16, 90 * 16);
        break;
    }
    case Kind::VolumeMuted: {
        QPainterPath spk;
        spk.moveTo(4, 9.5);
        spk.lineTo(8, 9.5);
        spk.lineTo(13, 5.5);
        spk.lineTo(13, 18.5);
        spk.lineTo(8, 14.5);
        spk.lineTo(4, 14.5);
        spk.closeSubpath();
        p.setBrush(color);
        p.drawPath(spk);
        p.drawLine(QPointF(16, 9.5), QPointF(20.5, 14.5));
        p.drawLine(QPointF(20.5, 9.5), QPointF(16, 14.5));
        break;
    }
    case Kind::MusicNote:
        p.drawLine(QPointF(10, 17), QPointF(10, 6));
        p.drawLine(QPointF(10, 6), QPointF(19, 4.5));
        p.drawLine(QPointF(19, 4.5), QPointF(19, 15));
        p.setBrush(color);
        p.drawEllipse(QPointF(7.8, 17.5), 2.5, 2.0);
        p.drawEllipse(QPointF(16.8, 15.5), 2.5, 2.0);
        break;
    case Kind::Folder: {
        QPainterPath fld;
        fld.moveTo(3, 6.5);
        fld.lineTo(9.5, 6.5);
        fld.lineTo(11.5, 9);
        fld.lineTo(21, 9);
        fld.lineTo(21, 18.5);
        fld.lineTo(3, 18.5);
        fld.closeSubpath();
        p.drawPath(fld);
        break;
    }
    case Kind::Globe:
        p.drawEllipse(QPointF(12, 12), 8.5, 8.5);
        p.drawEllipse(QPointF(12, 12), 4.0, 8.5);
        p.drawLine(QPointF(3.8, 12), QPointF(20.2, 12));
        break;
    case Kind::Video:
        p.drawRoundedRect(QRectF(3, 6.5, 13, 11), 2.0, 2.0);
        p.drawLine(QPointF(16, 10), QPointF(21, 7.5));
        p.drawLine(QPointF(21, 7.5), QPointF(21, 16.5));
        p.drawLine(QPointF(21, 16.5), QPointF(16, 14));
        break;
    case Kind::ChevronDown:
        p.drawLine(QPointF(6.5, 9.5), QPointF(12, 15));
        p.drawLine(QPointF(12, 15), QPointF(17.5, 9.5));
        break;
    case Kind::ChevronUp:
        p.drawLine(QPointF(6.5, 14.5), QPointF(12, 9));
        p.drawLine(QPointF(12, 9), QPointF(17.5, 14.5));
        break;
    case Kind::Debts:
        p.drawLine(QPointF(12, 4), QPointF(12, 20));
        p.drawLine(QPointF(6, 20), QPointF(18, 20));
        p.drawLine(QPointF(5, 7), QPointF(19, 7));
        p.drawArc(QRectF(3.5, 10, 5, 5), 180 * 16, 180 * 16);
        p.drawArc(QRectF(15.5, 10, 5, 5), 180 * 16, 180 * 16);
        p.drawLine(QPointF(6, 7), QPointF(3.5, 12.5));
        p.drawLine(QPointF(6, 7), QPointF(8.5, 12.5));
        p.drawLine(QPointF(18, 7), QPointF(15.5, 12.5));
        p.drawLine(QPointF(18, 7), QPointF(20.5, 12.5));
        break;
    case Kind::Settings:
        p.drawEllipse(QPointF(12, 12), 3.2, 3.2);
        p.drawEllipse(QPointF(12, 12), 7.2, 7.2);
        p.drawLine(QPointF(12, 2.5), QPointF(12, 5));
        p.drawLine(QPointF(12, 19), QPointF(12, 21.5));
        p.drawLine(QPointF(2.5, 12), QPointF(5, 12));
        p.drawLine(QPointF(19, 12), QPointF(21.5, 12));
        break;
    case Kind::Close:
        p.drawLine(QPointF(6.5, 6.5), QPointF(17.5, 17.5));
        p.drawLine(QPointF(17.5, 6.5), QPointF(6.5, 17.5));
        break;
    case Kind::Expand:
        p.drawLine(QPointF(4, 9), QPointF(4, 4));
        p.drawLine(QPointF(4, 4), QPointF(9, 4));
        p.drawLine(QPointF(15, 4), QPointF(20, 4));
        p.drawLine(QPointF(20, 4), QPointF(20, 9));
        p.drawLine(QPointF(20, 15), QPointF(20, 20));
        p.drawLine(QPointF(20, 20), QPointF(15, 20));
        p.drawLine(QPointF(9, 20), QPointF(4, 20));
        p.drawLine(QPointF(4, 20), QPointF(4, 15));
        break;
    case Kind::Rewind10:
        p.drawArc(QRectF(4.5, 5.5, 15, 14.5), -110 * 16, 290 * 16);
        p.drawLine(QPointF(7, 5), QPointF(10, 2.5));
        p.drawLine(QPointF(7, 5), QPointF(10, 7.5));
        p.drawLine(QPointF(9.5, 11.5), QPointF(9.5, 16));
        p.drawEllipse(QPointF(14, 13.7), 2.0, 2.2);
        break;
    case Kind::Forward10:
        p.drawArc(QRectF(4.5, 5.5, 15, 14.5), 290 * 16, -290 * 16);
        p.drawLine(QPointF(17, 5), QPointF(14, 2.5));
        p.drawLine(QPointF(17, 5), QPointF(14, 7.5));
        p.drawLine(QPointF(9.5, 11.5), QPointF(9.5, 16));
        p.drawEllipse(QPointF(14, 13.7), 2.0, 2.2);
        break;
    case Kind::Playlist:
        p.drawLine(QPointF(4, 6.5), QPointF(17, 6.5));
        p.drawLine(QPointF(4, 11.5), QPointF(17, 11.5));
        p.drawLine(QPointF(4, 16.5), QPointF(12, 16.5));
        p.drawLine(QPointF(16, 15.5), QPointF(16, 20));
        p.drawLine(QPointF(16, 15.5), QPointF(20.5, 14.5));
        break;
    case Kind::Eye:
        p.drawArc(QRectF(2.5, 6.5, 19, 11), 0, 180 * 16);
        p.drawArc(QRectF(2.5, 6.5, 19, 11), 180 * 16, 180 * 16);
        p.drawEllipse(QPointF(12, 12), 2.8, 2.8);
        break;
    case Kind::EyeOff:
        p.drawArc(QRectF(2.5, 6.5, 19, 11), 20 * 16, 140 * 16);
        p.drawArc(QRectF(2.5, 6.5, 19, 11), 200 * 16, 140 * 16);
        p.drawLine(QPointF(4, 4), QPointF(20, 20));
        break;
    case Kind::Lock:
        p.drawRoundedRect(QRectF(5, 11, 14, 9.5), 2.2, 2.2);
        p.drawArc(QRectF(8, 4.5, 8, 9), 0, 180 * 16);
        p.drawLine(QPointF(8, 9), QPointF(8, 11));
        p.drawLine(QPointF(16, 9), QPointF(16, 11));
        break;
    case Kind::Search:
        p.drawEllipse(QPointF(10.5, 10.5), 6.2, 6.2);
        p.drawLine(QPointF(15.2, 15.2), QPointF(20.5, 20.5));
        break;
    case Kind::Calendar:
        p.drawRoundedRect(QRectF(3.5, 5, 17, 15.5), 2.4, 2.4);
        p.drawLine(QPointF(3.5, 10), QPointF(20.5, 10));
        p.drawLine(QPointF(8, 2.8), QPointF(8, 6));
        p.drawLine(QPointF(16, 2.8), QPointF(16, 6));
        break;
    case Kind::Simulator:
        p.drawRoundedRect(QRectF(3.5, 4.5, 17, 15), 2.6, 2.6);
        p.drawLine(QPointF(7, 15.5), QPointF(10.5, 11.5));
        p.drawLine(QPointF(10.5, 11.5), QPointF(13.5, 13.5));
        p.drawLine(QPointF(13.5, 13.5), QPointF(17.5, 8.5));
        break;
    case Kind::Document: {
        QPainterPath doc;
        doc.moveTo(6.0, 3.5);
        doc.lineTo(14.5, 3.5);
        doc.lineTo(18.5, 7.5);
        doc.lineTo(18.5, 20.5);
        doc.lineTo(6.0, 20.5);
        doc.closeSubpath();
        p.drawPath(doc);
        p.drawLine(QPointF(14.5, 3.5), QPointF(14.5, 7.5));
        p.drawLine(QPointF(14.5, 7.5), QPointF(18.5, 7.5));
        p.drawLine(QPointF(8.8, 12.0), QPointF(15.6, 12.0));
        p.drawLine(QPointF(8.8, 15.8), QPointF(13.8, 15.8));
        break;
    }
    case Kind::Transfer:
        p.drawLine(QPointF(4.5, 8.5), QPointF(19.5, 8.5));
        p.drawLine(QPointF(15.5, 5.0), QPointF(19.5, 8.5));
        p.drawLine(QPointF(15.5, 12.0), QPointF(19.5, 8.5));
        p.drawLine(QPointF(19.5, 15.5), QPointF(4.5, 15.5));
        p.drawLine(QPointF(8.5, 12.0), QPointF(4.5, 15.5));
        p.drawLine(QPointF(8.5, 19.0), QPointF(4.5, 15.5));
        break;
    }

    return QIcon(pix);
}
