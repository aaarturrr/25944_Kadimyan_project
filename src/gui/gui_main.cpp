#include <QApplication>
#include <QMessageBox>

#include "catalog.h"
#include "errors.h"
#include "main_window.h"
#include "sqlite_storage.h"

using namespace music;

// Запуск: загрузить базу и показать окно
int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    try {
        SqliteStorage storage("catalog.db");
        Catalog catalog = storage.Load();
        MainWindow window(catalog, storage);
        window.show();
        return app.exec();
    } catch (const CatalogError& e) {
        QMessageBox::critical(nullptr, "Ошибка", QString::fromStdString(e.what()));
        return 1;
    }
}
