#include "editorwindow.h"
#include "countdelegate.h"
#include "polygon.h"

#include <QComboBox>
#include <QEvent>
#include <QFormLayout>
#include <QGraphicsItem>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QRegularExpressionValidator>
#include <QSet>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QSqlTableModel>
#include <QTableView>
#include <QVBoxLayout>

namespace {
enum ShapeType { Rectangle, Ellipse, Triangle, Hexagon };
enum ItemData { ShapeId, SavedPosition };
constexpr int sceneWidth = 640;
constexpr int gap = 12;
}

EditorWindow::EditorWindow(QWidget *parent) : QWidget(parent)
{
    setWindowTitle("Редактор фигур");
    resize(1000, 730);

    shapeType = new QComboBox;
    shapeType->addItem("Прямоугольник", Rectangle);
    shapeType->addItem("Эллипс", Ellipse);
    shapeType->addItem("Треугольник", Triangle);
    shapeType->addItem("Шестиугольник", Hexagon);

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
    panel->addSpacing(14);
    auto *hint = new QLabel("Выберите две фигуры,\nудерживая Ctrl.");
    panel->addWidget(hint);
    linkButton = new QPushButton("Соединить фигуры");
    linkButton->setEnabled(false);
    panel->addWidget(linkButton);
    deleteButton = new QPushButton("Удалить фигуру");
    deleteButton->setEnabled(false);
    panel->addWidget(deleteButton);
    panel->addStretch();

    filterId = new QLineEdit;
    filterCount = new QLineEdit;
    for (auto *field : {filterId, filterCount}) {
        field->setValidator(new QRegularExpressionValidator(QRegularExpression("[0-9]{0,19}"), field));
        field->setClearButtonEnabled(true);
        field->setPlaceholderText("Все");
        field->setMaximumWidth(110);
    }
    filterType = new QComboBox;
    filterType->addItem("Все типы");
    for (int i = 0; i < shapeType->count(); ++i)
        filterType->addItem(shapeType->itemText(i));

    auto *resetButton = new QPushButton("Сбросить фильтры");
    auto *filters = new QHBoxLayout;
    filters->addWidget(new QLabel("Номер"));
    filters->addWidget(filterId);
    filters->addSpacing(10);
    filters->addWidget(new QLabel("Тип"));
    filters->addWidget(filterType);
    filters->addSpacing(10);
    filters->addWidget(new QLabel("Всего этого типа"));
    filters->addWidget(filterCount);
    filters->addStretch();
    filters->addWidget(resetButton);

    scene = new QGraphicsScene(this);
    scene->setSceneRect(0, 0, sceneWidth, 360);
    view = new QGraphicsView(scene);
    view->setRenderHint(QPainter::Antialiasing);
    view->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    view->setBackgroundBrush(Qt::white);

    model = new QSqlTableModel(this);
    model->setTable("shape_details");
    model->setSort(0, Qt::AscendingOrder);
    const QStringList headers = {"№", "Фигура", "Ширина", "Высота", "X", "Y", "Всего этого типа", "Связи (№)"};
    for (int i = 0; i < headers.size(); ++i)
        model->setHeaderData(i, Qt::Horizontal, headers[i]);

    table = new QTableView;
    table->setModel(model);
    table->setItemDelegateForColumn(6, new CountDelegate(table));
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    table->verticalHeader()->hide();
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(6, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(7, QHeaderView::ResizeToContents);
    table->setAlternatingRowColors(true);

    auto *top = new QHBoxLayout;
    top->addLayout(panel);
    top->addWidget(view, 1);
    auto *layout = new QVBoxLayout(this);
    layout->addLayout(top, 2);
    layout->addLayout(filters);
    layout->addWidget(table, 1);

    if (refreshTable())
        loadLinks();
    else
        addButton->setEnabled(false);

    connect(filterId, &QLineEdit::textChanged, this, &EditorWindow::refreshTable);
    connect(filterCount, &QLineEdit::textChanged, this, &EditorWindow::refreshTable);
    connect(filterType, &QComboBox::currentTextChanged, this, &EditorWindow::refreshTable);
    connect(resetButton, &QPushButton::clicked, this, &EditorWindow::resetFilters);
    connect(deleteButton, &QPushButton::clicked, this, &EditorWindow::deleteShape);

    scene->installEventFilter(this);
    connect(addButton, &QPushButton::clicked, this, &EditorWindow::addShape);
    connect(linkButton, &QPushButton::clicked, this, &EditorWindow::addLink);
    connect(scene, &QGraphicsScene::changed, this, &EditorWindow::updateLines);
    connect(scene, &QGraphicsScene::selectionChanged, this, &EditorWindow::selectRows);
    connect(table->selectionModel(), &QItemSelectionModel::selectionChanged, this, [this] {
        QSignalBlocker block(scene);
        scene->clearSelection();
        for (const auto &row : table->selectionModel()->selectedRows()) {
            auto *item = shapes.value(row.data().toLongLong());
            if (item)
                item->setSelected(true);
        }
        updateButtons();
    });
    connect(table, &QTableView::clicked, this, [this](const QModelIndex &index) {
        auto *clicked = shapes.value(model->record(index.row()).value("id").toLongLong());
        if (clicked)
            view->ensureVisible(clicked);
    });
}

void EditorWindow::updateButtons()
{
    Link link = selectedPair();
    linkButton->setEnabled(link.first != link.second && !lines.contains(link));
    deleteButton->setEnabled(scene->selectedItems().size() == 1);
}

void EditorWindow::selectRows()
{
    // Не вызываем повторно обработчик выбора на сцене.
    auto *selection = table->selectionModel();
    QSignalBlocker block(selection);
    selection->clearSelection();
    for (int row = 0; row < model->rowCount(); ++row) {
        auto index = model->index(row, 0);
        auto *item = shapes.value(index.data().toLongLong());
        if (item && item->isSelected())
            selection->select(index, QItemSelectionModel::Select | QItemSelectionModel::Rows);
    }
    table->viewport()->update();
    updateButtons();
}

void EditorWindow::resetFilters()
{
    QSignalBlocker idBlock(filterId);
    QSignalBlocker typeBlock(filterType);
    QSignalBlocker countBlock(filterCount);
    filterId->clear();
    filterType->setCurrentIndex(0);
    filterCount->clear();
    refreshTable();
}

bool EditorWindow::refreshTable()
{
    QStringList conditions;
    if (!filterId->text().isEmpty())
        conditions << QString("id = %1").arg(filterId->text().toLongLong());
    if (filterType->currentIndex() > 0)
        conditions << QString("type = '%1'").arg(filterType->currentText());
    if (!filterCount->text().isEmpty())
        conditions << QString("total = %1").arg(filterCount->text().toLongLong());

    QString filter = conditions.join(" AND ");
    // После setFilter модель сама повторяет запрос.
    bool filterChanged = model->filter() != filter;
    if (filterChanged)
        model->setFilter(filter);
    else
        model->select();
    if (model->lastError().isValid()) {
        QMessageBox::warning(this, "Ошибка чтения", model->lastError().text());
        return false;
    }

    while (model->canFetchMore())
        model->fetchMore();

    QSet<qint64> visible;
    for (int row = 0; row < model->rowCount(); ++row) {
        qint64 id = model->index(row, 0).data().toLongLong();
        visible.insert(id);
        if (!shapes.contains(id))
            drawShape(model->record(row));
    }
    for (auto it = shapes.cbegin(); it != shapes.cend(); ++it)
        it.value()->setVisible(visible.contains(it.key()));
    for (auto it = lines.cbegin(); it != lines.cend(); ++it) {
        Link pair = it.key();
        it.value()->setVisible(visible.contains(pair.first) && visible.contains(pair.second));
    }
    if (filterChanged && model->rowCount() > 0) {
        auto *first = shapes.value(model->index(0, 0).data().toLongLong());
        if (first)
            view->ensureVisible(first);
    }
    selectRows();
    return true;
}

QPointF EditorWindow::freePosition(int width, int height) const
{
    // Проверяем и перемещённые фигуры, чтобы новая не закрыла старую.
    for (int y = gap; ; y += height + gap) {
        for (int x = gap; x + width + gap <= sceneWidth; x += width + gap) {
            QRectF area(x, y, width, height);
            bool occupied = false;
            for (auto *item : shapes) {
                if (area.intersects(item->sceneBoundingRect())) {
                    occupied = true;
                    break;
                }
            }
            if (!occupied)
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

    // Новая фигура должна быть видна даже при включённом фильтре.
    qint64 id = query.lastInsertId().toLongLong();
    resetFilters();
    auto *item = shapes.value(id);
    if (item) {
        scene->clearSelection();
        item->setSelected(true);
        view->ensureVisible(item);
        table->scrollToBottom();
    }
}

void EditorWindow::deleteShape()
{
    auto selected = scene->selectedItems();
    if (selected.size() != 1)
        return;

    qint64 id = selected.first()->data(ShapeId).toLongLong();
    QMessageBox question(QMessageBox::Question, "Удаление фигуры",
                         QString("Удалить фигуру №%1 и все её связи?").arg(id),
                         QMessageBox::NoButton, this);
    auto *remove = question.addButton("Удалить", QMessageBox::DestructiveRole);
    question.setDefaultButton(question.addButton("Отмена", QMessageBox::RejectRole));
    question.exec();
    if (question.clickedButton() != remove)
        return;

    QSqlQuery query;
    query.prepare("DELETE FROM shapes WHERE id = ?");
    query.addBindValue(id);
    if (!query.exec()) {
        QMessageBox::warning(this, "Ошибка удаления", query.lastError().text());
        return;
    }

    // В SQLite связи удаляет ON DELETE CASCADE. На сцене убираем их сами.
    scene->clearSelection();
    for (const auto &link : lines.keys()) {
        if (link.first == id || link.second == id)
            delete lines.take(link);
    }
    delete shapes.take(id);
    refreshTable();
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
    case Triangle:
    case Hexagon: {
        bool hexagon = shapeType->itemData(index).toInt() == Hexagon;
        auto points = polygonPoints(QRectF(0, 0, width, height), hexagon);
        QColor color(hexagon ? "#c7b5ea" : "#f0c58f");
        item = scene->addPolygon(points, pen, QBrush(color));
        break;
    }
    default:
        return;
    }

    auto id = record.value("id");
    shapes.insert(id.toLongLong(), item);
    item->setPos(record.value("x").toDouble(), record.value("y").toDouble());
    scene->setSceneRect(scene->sceneRect().united(item->sceneBoundingRect()));
    item->setFlags(QGraphicsItem::ItemIsMovable | QGraphicsItem::ItemIsSelectable);
    item->setData(ShapeId, id);
    item->setData(SavedPosition, item->pos());
    item->setToolTip(QString("№%1 — %2 (%3 × %4)")
                     .arg(id.toString()).arg(type).arg(width).arg(height));
}

EditorWindow::Link EditorWindow::selectedPair() const
{
    const auto selected = scene->selectedItems();
    if (selected.size() != 2)
        return {};

    qint64 first = selected[0]->data(ShapeId).toLongLong();
    qint64 second = selected[1]->data(ShapeId).toLongLong();
    return {qMin(first, second), qMax(first, second)};
}

void EditorWindow::addLink()
{
    Link link = selectedPair();
    if (link.first == link.second || lines.contains(link))
        return;

    QSqlQuery query;
    query.prepare("INSERT INTO links (first_id, second_id) VALUES (?, ?)");
    query.addBindValue(link.first);
    query.addBindValue(link.second);
    if (!query.exec()) {
        QMessageBox::warning(this, "Ошибка создания связи", query.lastError().text());
        return;
    }

    drawLink(link);
    scene->clearSelection();
    refreshTable();
}

void EditorWindow::loadLinks()
{
    QSqlQuery query;
    if (!query.exec("SELECT first_id, second_id FROM links")) {
        QMessageBox::warning(this, "Ошибка чтения связей", query.lastError().text());
        return;
    }
    while (query.next())
        drawLink({query.value(0).toLongLong(), query.value(1).toLongLong()});
}

void EditorWindow::drawLink(const Link &link)
{
    if (!shapes.contains(link.first) || !shapes.contains(link.second))
        return;

    auto *line = scene->addLine(linkSegment(link), QPen(QColor("#405d73"), 2));
    line->setZValue(-1);
    line->setAcceptedMouseButtons(Qt::NoButton);
    lines.insert(link, line);
}

QLineF EditorWindow::linkSegment(const Link &link) const
{
    auto *first = shapes.value(link.first);
    auto *second = shapes.value(link.second);
    return QLineF(first->sceneBoundingRect().center(), second->sceneBoundingRect().center());
}

void EditorWindow::updateLines()
{
    for (auto it = lines.cbegin(); it != lines.cend(); ++it) {
        QLineF segment = linkSegment(it.key());
        // Изменение линии тоже вызывает сигнал changed.
        if (it.value()->line() != segment)
            it.value()->setLine(segment);
    }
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
