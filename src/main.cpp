#include "database.h"
#include "mainwindow.h"

#include <QApplication>
#include <QMessageBox>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("Pulse Library");
    QApplication::setApplicationVersion("1.0.0");
    QApplication::setOrganizationName("Pulse Library");

    if (!Database::instance().open()) {
        QMessageBox::critical(nullptr, "Database error", Database::instance().lastError());
        return 1;
    }
    if (!Database::instance().seedDemoData()) {
        QMessageBox::critical(nullptr, "Database error", Database::instance().lastError());
        return 1;
    }

    MainWindow window;
    window.show();
    return app.exec();
}
