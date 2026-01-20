#include <QApplication>
#include <QCoreApplication>
#include <QDebug>
#include "GUI/MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    // Force Qt to look for drivers in the current directory
    QString appDir = QCoreApplication::applicationDirPath();
    QCoreApplication::addLibraryPath(appDir);

    MainWindow mainWindow;
    mainWindow.show();

    return app.exec();
}

