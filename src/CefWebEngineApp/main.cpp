#include <QApplication>
#include <QTimer>
#include <QTabWidget>

#include "CefWebEngineCore/CefWebEngine.h"
#include "WebView.h"

int main(int argc, char *argv [])
{
    QApplication app(argc, argv);

    CefWebEngine engine;

    WebView view;
    view.resize(1024, 768);
    view.show();

    return app.exec();
}