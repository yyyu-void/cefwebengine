#include <QApplication>

#include "CefWebEngineCore/CefWebEngine.h"
#include "CefWebEngineWidgets/CefWebEngineView.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    CefWebEngine engine;

    CefWebEngineView view;
    view.resize(800, 600);
    view.load(QUrl("https://www.baidu.com"));
    view.show();

    return app.exec();
}