#include "editorwindow.h"

#include <QComboBox>
#include <QFormLayout>
#include <QGraphicsItem>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QPainter>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace {
enum ShapeType { Rectangle, Ellipse, Triangle };
constexpr int sceneWidth = 640;
constexpr int gap = 12;
}

EditorWindow::EditorWindow(QWidget *parent) : QWidget(parent)
{
    setWindowTitle("Редактор фигур");
    resize(920, 540);

    shapeType = new QComboBox;
    shapeType->addItem("Прямоугольник", Rectangle);
    shapeType->addItem("Эллипс", Ellipse);
    shapeType->addItem("Треугольник", Triangle);

    shapeWidth = new QSpinBox;
    shapeHeight = new QSpinBox;
    for (QSpinBox *field : {shapeWidth, shapeHeight}) {
        field->setRange(10, 250);
        field->setSuffix(" пикс.");
    }
    shapeWidth->setValue(100);
    shapeHeight->setValue(70);

    auto *form = new QFormLayout;
    form->addRow("Фигура", shapeType);
    form->addRow("Ширина", shapeWidth);
    form->addRow("Высота", shapeHeight);
    auto *addButton = new QPushButton("Добавить фигуру");
    auto *panel = new QVBoxLayout;
    panel->addLayout(form);
    panel->addWidget(addButton);
    panel->addStretch();

    scene = new QGraphicsScene(this);
    auto *view = new QGraphicsView(scene);
    view->setRenderHint(QPainter::Antialiasing);
    view->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    view->setBackgroundBrush(Qt::white);

    auto *layout = new QHBoxLayout(this);
    layout->addLayout(panel);
    layout->addWidget(view, 1);
    connect(addButton, &QPushButton::clicked, this, &EditorWindow::addShape);
}

void EditorWindow::addShape()
{
    int width = shapeWidth->value();
    int height = shapeHeight->value();
    QPen pen(QColor("#264556"), 2);
    QGraphicsItem *item = nullptr;

    switch (shapeType->currentData().toInt()) {
    case Rectangle:
        item = scene->addRect(0, 0, width, height, pen, QBrush(QColor("#95c9d5")));
        break;
    case Ellipse:
        item = scene->addEllipse(0, 0, width, height, pen, QBrush(QColor("#a8d1b3")));
        break;
    case Triangle: {
        QPolygonF triangle;
        triangle << QPointF(width / 2.0, 0) << QPointF(width, height) << QPointF(0, height);
        item = scene->addPolygon(triangle, pen, QBrush(QColor("#f0c58f")));
        break;
    }
    default:
        return;
    }

    // Когда ряд заполнен, следующая фигура появляется под самой высокой.
    if (nextX + width + gap > sceneWidth) {
        nextX = gap;
        nextY += rowHeight + gap;
        rowHeight = 0;
    }
    item->setPos(nextX, nextY);
    nextX += width + gap;
    rowHeight = qMax(rowHeight, height);

    item->setFlags(QGraphicsItem::ItemIsMovable | QGraphicsItem::ItemIsSelectable);
    item->setData(0, nextId);
    item->setToolTip(QString("№%1 — %2 (%3 × %4)")
                     .arg(nextId).arg(shapeType->currentText()).arg(width).arg(height));
    ++nextId;
}
