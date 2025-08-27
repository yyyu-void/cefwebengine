#include <QCoreApplication>

#include "include/cef_app.h"

#include "CefWebEngineCore/CefWebEngine.h"

CefWebEngine *CefWebEngine::self = nullptr;

CefWebEngine::CefWebEngine(int argc, char *argv[], QObject *parent)
    : QObject(parent)
{
    if (self)
        qFatal("CefWebEngine already has a instace, don't create again.");

    self = this;

    QString subProcessPath = QCoreApplication::applicationDirPath() + "/CefWebEngineSubProcess.exe";

    CefMainArgs args(GetModuleHandle(NULL));
    CefSettings settings;
    settings.no_sandbox = true;
    CefString(&settings.browser_subprocess_path) = subProcessPath.toStdU16String();

    CefInitialize(args, settings, nullptr, nullptr);
}

CefWebEngine::~CefWebEngine()
{
    CefShutdown();
}
