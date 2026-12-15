#include "editorwindow.h"

#include <QApplication>
#include <QDir>
#include <QMessageBox>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>

QString openDatabase()
{
    QString folder = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (folder.isEmpty() || !QDir().mkpath(folder))
        return "Не удалось создать каталог для базы данных.";

    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(folder + "/shapes.sqlite");
    if (!db.open())
        return db.lastError().text();

    QSqlQuery query;
    if (!query.exec(R"(
        CREATE TABLE IF NOT EXISTS shapes (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            type TEXT NOT NULL,
            width INTEGER NOT NULL,
            height INTEGER NOT NULL,
            x REAL NOT NULL,
            y REAL NOT NULL
        )
    )"))
        return query.lastError().text();

    // У всех фигур одного типа общий счётчик. Вычисляем его при чтении таблицы.
    if (!query.exec(R"(
        CREATE VIEW IF NOT EXISTS shape_list AS
        SELECT s.id, s.type, s.width, s.height, s.x, s.y, counts.total
        FROM shapes AS s
        JOIN (SELECT type, COUNT(*) AS total FROM shapes GROUP BY type) AS counts
        ON counts.type = s.type
    )"))
        return query.lastError().text();

    return {};
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("qt-shape-editor");

    QString error = openDatabase();
    if (!error.isEmpty()) {
        QMessageBox::critical(nullptr, "Ошибка SQLite", error);
        return 1;
    }

    EditorWindow window;
    window.show();
    return app.exec();
}
