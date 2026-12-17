#include "countdelegate.h"
#include "polygon.h"

#include <QPainter>

void CountDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const
{
    // Оставляем точное число и стандартный фон выделенной строки.
    QStyledItemDelegate::paint(painter, option, index);

    int total = index.data().toInt();
    int icons = 1;
    if (total > 10)
        icons = 3;
    else if (total >= 4)
        icons = 2;

    QString type = index.sibling(index.row(), 1).data().toString();
    painter->save();
    painter->setClipRect(option.rect);
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(QColor("#264556"));

    int x = option.rect.right() - 8 - icons * 22;
    int y = option.rect.center().y() - 6;
    for (int i = 0; i < icons; ++i) {
        if (type == "Прямоугольник") {
            painter->setBrush(QColor("#95c9d5"));
            painter->drawRect(x, y, 16, 12);
        } else if (type == "Эллипс") {
            painter->setBrush(QColor("#a8d1b3"));
            painter->drawEllipse(x, y, 16, 12);
        } else if (type == "Треугольник" || type == "Шестиугольник") {
            bool hexagon = type == "Шестиугольник";
            painter->setBrush(QColor(hexagon ? "#c7b5ea" : "#f0c58f"));
            painter->drawPolygon(polygonPoints(QRectF(x, y, 16, 12), hexagon));
        }
        x += 22;
    }
    painter->restore();
}
