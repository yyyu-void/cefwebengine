#include <QCoreApplication>
#include <QStandardPaths>

#include "include/cef_app.h"

#include "CefWebEngineCore/CefWebEngine.h"

CefWebEngine *CefWebEngine::self = nullptr;

CefWebEngine::CefWebEngine(int argc, char *argv [], QObject *parent)
    : QObject(parent)
{
    if (self)
        qFatal("CefWebEngine already has a instace, don't create again.");

    self = this;

    QString subProcessPath = QCoreApplication::applicationDirPath() + "/CefWebEngineProcess.exe";

    CefSettings settings;
    settings.no_sandbox = true;
    settings.multi_threaded_message_loop = true;
    settings.windowless_rendering_enabled = false;
    settings.log_severity = LOGSEVERITY_DISABLE;
    CefString(&settings.browser_subprocess_path) = subProcessPath.toStdU16String();
    CefString(&settings.cache_path) = QStandardPaths::writableLocation(QStandardPaths::CacheLocation).toStdU16String();
    CefString(&settings.root_cache_path) = QStandardPaths::writableLocation(QStandardPaths::CacheLocation).toStdU16String();

    CefInitialize(CefMainArgs(GetModuleHandle(NULL)), settings, nullptr, nullptr);
}

CefWebEngine::~CefWebEngine()
{
    CefShutdown();
}
