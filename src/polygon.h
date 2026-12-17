#pragma once

#include <QPolygonF>

// Одинаковые пропорции у фигуры на сцене и у значка в таблице.
inline QPolygonF polygonPoints(const QRectF &rect, bool hexagon)
{
    QPolygonF points;
    if (hexagon) {
        double offset = rect.width() / 4;
        points << QPointF(rect.left() + offset, rect.top())
               << QPointF(rect.right() - offset, rect.top())
               << QPointF(rect.right(), rect.center().y())
               << QPointF(rect.right() - offset, rect.bottom())
               << QPointF(rect.left() + offset, rect.bottom())
               << QPointF(rect.left(), rect.center().y());
    } else {
        points << QPointF(rect.center().x(), rect.top()) << rect.bottomRight() << rect.bottomLeft();
    }
    return points;
}
