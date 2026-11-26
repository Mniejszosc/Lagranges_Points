#include <QApplication>
#include <QCoreApplication>
#include <QSurfaceFormat>
#include "main.h"

int main(int argc, char *argv[]) {
    // Format OpenGL musi byc ustawiony PRZED utworzeniem QApplication.
    // Na macOS bez tego dostaniemy kontekst 2.1 i viewer nie ruszy.
    QSurfaceFormat fmt;
    fmt.setVersion(3, 3);
    fmt.setProfile(QSurfaceFormat::CoreProfile);
    fmt.setDepthBufferSize(24);
    fmt.setSamples(4);   // antyaliasing MSAA
    QSurfaceFormat::setDefaultFormat(fmt);

    QApplication app(argc, argv);
    QCoreApplication::setApplicationName("LagrangesPoints");   // nazwa katalogu z settings.bin

    MainFrame mainFrame;
    mainFrame.show();

    return app.exec();
}