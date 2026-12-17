#pragma once

#include <QStyledItemDelegate>

class CountDelegate : public QStyledItemDelegate {
public:
    explicit CountDelegate(QObject *parent) : QStyledItemDelegate(parent) {}

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
};
