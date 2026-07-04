#include <QApplication>
#include <QCoreApplication>
#include "MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName("Тренажёр ПДД");
    QCoreApplication::setApplicationVersion("1.0");
    MainWindow window;
    window.show();
    return app.exec();
}