#pragma once

#include <QLineF>
#include <QMap>
#include <QWidget>

class QComboBox;
class QGraphicsItem;
class QGraphicsLineItem;
class QGraphicsScene;
class QGraphicsView;
class QLineEdit;
class QPushButton;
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
    void deleteShape();
    void resetFilters();
    void updateButtons();
    void selectRows();
    QPointF freePosition(int width, int height) const;
    bool refreshTable();
    void drawShape(const QSqlRecord &record);
    void savePositions();

    using Link = QPair<qint64, qint64>;
    Link selectedPair() const;
    void addLink();
    void loadLinks();
    void drawLink(const Link &link);
    QLineF linkSegment(const Link &link) const;
    void updateLines();

    QMap<qint64, QGraphicsItem *> shapes;
    QMap<Link, QGraphicsLineItem *> lines;
    QPushButton *linkButton;
    QPushButton *deleteButton;
    QLineEdit *filterId;
    QComboBox *filterType;
    QLineEdit *filterCount;
    QGraphicsScene *scene;
    QGraphicsView *view;
    QComboBox *shapeType;
    QSpinBox *shapeWidth;
    QSpinBox *shapeHeight;
    QSqlTableModel *model;
    QTableView *table;
};
