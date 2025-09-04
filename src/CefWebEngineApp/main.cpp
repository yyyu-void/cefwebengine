#include <QApplication>

#include "CefWebEngineCore/CefWebEngine.h"
#include "MainWindow.h"

int main(int argc, char *argv [])
{
    QApplication app(argc, argv);

    CefWebEngine engine;

    MainWindow window;
    window.resize(1024, 768);
    window.show();

    return app.exec();
}