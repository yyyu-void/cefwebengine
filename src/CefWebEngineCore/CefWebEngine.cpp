#include "include/cef_app.h"

#include "CefWebEngineCore/CefWebEngine.h"

CefWebEngine *CefWebEngine::self = nullptr;

CefWebEngine::CefWebEngine(int argc, char *argv[], QObject *parent)
    : QObject(parent)
{
    if (self)
        qFatal("CefWebEngine already has a instace, don't create again.");

    self = this;

    CefMainArgs args(GetModuleHandle(NULL));
    CefSettings settings;
    settings.no_sandbox = true;
    CefInitialize(args, settings, nullptr, nullptr);
}

CefWebEngine::~CefWebEngine()
{
    CefShutdown();
}
