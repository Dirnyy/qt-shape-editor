#pragma once

#include <QWidget>

class QComboBox;
class QGraphicsScene;
class QSpinBox;

class EditorWindow : public QWidget {
public:
    explicit EditorWindow(QWidget *parent = nullptr);

private:
    void addShape();

    QGraphicsScene *scene;
    QComboBox *shapeType;
    QSpinBox *shapeWidth;
    QSpinBox *shapeHeight;
    int nextId = 1;
    int nextX = 12;
    int nextY = 12;
    int rowHeight = 0;
};
