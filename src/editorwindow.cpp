#include "editorwindow.h"

#include <QComboBox>
#include <QEvent>
#include <QFormLayout>
#include <QGraphicsItem>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QHeaderView>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QSpinBox>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QSqlTableModel>
#include <QTableView>
#include <QVBoxLayout>

namespace {
enum ShapeType { Rectangle, Ellipse, Triangle };
enum ItemData { ShapeId, SavedPosition };
constexpr int sceneWidth = 640;
constexpr int gap = 12;
}

EditorWindow::EditorWindow(QWidget *parent) : QWidget(parent)
{
    setWindowTitle("Редактор фигур");
    resize(960, 680);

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
    scene->setSceneRect(0, 0, sceneWidth, 360);
    view = new QGraphicsView(scene);
    view->setRenderHint(QPainter::Antialiasing);
    view->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    view->setBackgroundBrush(Qt::white);

    model = new QSqlTableModel(this);
    model->setTable("shape_list");
    model->setSort(0, Qt::AscendingOrder);
    const QStringList headers = {"№", "Фигура", "Ширина", "Высота", "X", "Y", "Всего этого типа"};
    for (int i = 0; i < headers.size(); ++i)
        model->setHeaderData(i, Qt::Horizontal, headers[i]);

    table = new QTableView;
    table->setModel(model);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->verticalHeader()->hide();
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(6, QHeaderView::ResizeToContents);
    table->setAlternatingRowColors(true);

    auto *top = new QHBoxLayout;
    top->addLayout(panel);
    top->addWidget(view, 1);
    auto *layout = new QVBoxLayout(this);
    layout->addLayout(top, 2);
    layout->addWidget(table, 1);

    if (refreshTable()) {
        for (int row = 0; row < model->rowCount(); ++row)
            drawShape(model->record(row));
    } else {
        addButton->setEnabled(false);
    }

    scene->installEventFilter(this);
    connect(addButton, &QPushButton::clicked, this, &EditorWindow::addShape);
    connect(table, &QTableView::clicked, this, [this](const QModelIndex &index) {
        auto id = model->record(index.row()).value("id");
        scene->clearSelection();
        for (auto *item : scene->items()) {
            if (item->data(ShapeId) == id) {
                item->setSelected(true);
                view->ensureVisible(item);
                break;
            }
        }
    });
}

bool EditorWindow::refreshTable()
{
    if (!model->select()) {
        QMessageBox::warning(this, "Ошибка чтения", model->lastError().text());
        return false;
    }

    // SQLite отдаёт большой результат частями. На сцену нужны все строки.
    while (model->canFetchMore())
        model->fetchMore();
    return true;
}

QPointF EditorWindow::freePosition(int width, int height) const
{
    // Проверяем и перемещённые фигуры, чтобы новая не закрыла старую.
    for (int y = gap; ; y += height + gap) {
        for (int x = gap; x + width + gap <= sceneWidth; x += width + gap) {
            QRectF area(x, y, width, height);
            if (scene->items(area, Qt::IntersectsItemBoundingRect).isEmpty())
                return QPointF(x, y);
        }
    }
}

void EditorWindow::addShape()
{
    int width = shapeWidth->value();
    int height = shapeHeight->value();
    QPointF pos = freePosition(width, height);

    QSqlQuery query;
    query.prepare("INSERT INTO shapes (type, width, height, x, y) VALUES (?, ?, ?, ?, ?)");
    query.addBindValue(shapeType->currentText());
    query.addBindValue(width);
    query.addBindValue(height);
    query.addBindValue(pos.x());
    query.addBindValue(pos.y());
    if (!query.exec()) {
        QMessageBox::warning(this, "Ошибка добавления", query.lastError().text());
        return;
    }

    auto id = query.lastInsertId();
    if (!refreshTable())
        return;
    for (int row = model->rowCount() - 1; row >= 0; --row) {
        auto record = model->record(row);
        if (record.value("id") == id) {
            drawShape(record);
            table->selectRow(row);
            scene->clearSelection();
            view->ensureVisible(QRectF(pos, QSizeF(width, height)));
            break;
        }
    }
}

void EditorWindow::drawShape(const QSqlRecord &record)
{
    int width = record.value("width").toInt();
    int height = record.value("height").toInt();
    QString type = record.value("type").toString();
    QPen pen(QColor("#264556"), 2);
    QGraphicsItem *item = nullptr;

    int index = shapeType->findText(type);
    if (index < 0)
        return;
    switch (shapeType->itemData(index).toInt()) {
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

    auto id = record.value("id");
    item->setPos(record.value("x").toDouble(), record.value("y").toDouble());
    scene->setSceneRect(scene->sceneRect().united(item->sceneBoundingRect()));
    item->setFlags(QGraphicsItem::ItemIsMovable | QGraphicsItem::ItemIsSelectable);
    item->setData(ShapeId, id);
    item->setData(SavedPosition, item->pos());
    item->setToolTip(QString("№%1 — %2 (%3 × %4)")
                     .arg(id.toString()).arg(type).arg(width).arg(height));
}

bool EditorWindow::eventFilter(QObject *object, QEvent *event)
{
    if (object == scene && event->type() == QEvent::GraphicsSceneMouseRelease)
        savePositions();
    return QWidget::eventFilter(object, event);
}

void EditorWindow::savePositions()
{
    QList<QGraphicsItem *> moved;
    for (auto *item : scene->selectedItems()) {
        if (item->pos() != item->data(SavedPosition).toPointF())
            moved.append(item);
    }
    if (moved.isEmpty())
        return;

    // Мышью можно перетащить сразу несколько выделенных фигур.
    QSqlDatabase db = model->database();
    bool ok = db.transaction();
    QSqlQuery query(db);
    if (ok)
        ok = query.prepare("UPDATE shapes SET x = ?, y = ? WHERE id = ?");
    for (auto *item : moved) {
        if (!ok)
            break;
        query.bindValue(0, item->x());
        query.bindValue(1, item->y());
        query.bindValue(2, item->data(ShapeId));
        ok = query.exec() && query.numRowsAffected() == 1;
    }

    if (!ok || !db.commit()) {
        db.rollback();
        for (auto *item : moved)
            item->setPos(item->data(SavedPosition).toPointF());
        QMessageBox::warning(this, "Ошибка записи", "Не удалось сохранить положение фигур.");
        return;
    }

    for (auto *item : moved) {
        item->setData(SavedPosition, item->pos());
        scene->setSceneRect(scene->sceneRect().united(item->sceneBoundingRect()));
    }
    refreshTable();
}
