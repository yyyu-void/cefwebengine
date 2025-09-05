#include <QApplication>

#include "CefWebEngineCore/CefWebEngine.h"
#include "MainWindow.h"

int main(int argc, char *argv [])
{
    QApplication app(argc, argv);

    CefWebEngine engine;

    MainWindow window;
    window.show();

    return app.exec();
}