
#include "mainwindow.h"

#include <QApplication>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    QApplication::setApplicationName("Sao Visual");
    QApplication::setApplicationVersion("1.0.0");
    QApplication::setOrganizationName("Neptune Corporation");

    MainWindow window;
    window.show();

    return app.exec();
}
