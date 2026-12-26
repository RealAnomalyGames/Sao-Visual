#include "mainwindow.h"

#include <QApplication>

int main(int argc, char* argv[])
{
    QApplication application(argc, argv);

    QApplication::setApplicationName("Sao Visual");
    QApplication::setOrganizationName("Neptune Corporation");

    MainWindow window;
    window.show();

    return application.exec();
}
