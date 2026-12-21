#include "MainWindow.h"

#include <QApplication>
#include <QFile>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    app.setApplicationName("SafeZone Sentinel");
    app.setOrganizationName("SafeZone");

    // The executable lives in build/, so this works from any directory
    QFile styleFile(app.applicationDirPath() + "/../gui/style.qss");

    if (styleFile.open(QFile::ReadOnly | QFile::Text)) {
        app.setStyleSheet(QString::fromUtf8(styleFile.readAll()));
        styleFile.close();
    }

    MainWindow window;
    window.show();

    return app.exec();
}