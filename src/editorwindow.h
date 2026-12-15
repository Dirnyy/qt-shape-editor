#pragma once

#include <QWidget>

class QComboBox;
class QGraphicsScene;
class QGraphicsView;
class QSpinBox;
class QSqlRecord;
class QSqlTableModel;
class QTableView;

class EditorWindow : public QWidget {
public:
    explicit EditorWindow(QWidget *parent = nullptr);

protected:
    bool eventFilter(QObject *object, QEvent *event) override;

private:
    void addShape();
    QPointF freePosition(int width, int height) const;
    bool refreshTable();
    void drawShape(const QSqlRecord &record);
    void savePositions();

    QGraphicsScene *scene;
    QGraphicsView *view;
    QComboBox *shapeType;
    QSpinBox *shapeWidth;
    QSpinBox *shapeHeight;
    QSqlTableModel *model;
    QTableView *table;
};
