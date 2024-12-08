#include <QApplication>
#include "src/ui/mainwindow.h"
#include "Eigen/Core"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    MainWindow window;
    window.show();
    return app.exec();
}