#include <QCoreApplication>
#include <QStandardPaths>
#include <QTimer>
#include <QThread>
#include <QMutex>
#include <QMap>
#include <QSize>
#include <QVariant>

#include <include/cef_app.h>
#include <include/cef_version.h>
#include <include/cef_client.h>

#include "CefWebEngineCore/CefWebEngine.h"
#include "CefWebEngineCore/CefWebEnginePage.h"
#include "CefWebEnginePrivate.h"

CefWebEngine *CefWebEngine::self = nullptr;

CefWebEngine::CefWebEngine(QObject *parent)
    : QObject(parent),
    d_ptr(new CefWebEnginePrivate(this))
{
    Q_D(CefWebEngine);
    if (self)
        qFatal("CefWebEngine already has a instace, don't create again.");

    self = this;

    QString subProcessPath = QCoreApplication::applicationDirPath() + "/CefWebEngineProcess.exe";

#if CEF_VERSION_MAJOR < 112
    CefEnableHighDPISupport();
#endif
    
    CefSettings settings;
    settings.no_sandbox = true;
    settings.multi_threaded_message_loop = true;
    settings.windowless_rendering_enabled = false;
    settings.pack_loading_disabled = false;
    settings.external_message_pump = false;
    //settings.log_severity = LOGSEVERITY_DISABLE;
    
    CefString(&settings.browser_subprocess_path) = subProcessPath.toStdU16String();
    CefString(&settings.cache_path) = QStandardPaths::writableLocation(QStandardPaths::CacheLocation).toStdU16String();
    CefString(&settings.root_cache_path) = QStandardPaths::writableLocation(QStandardPaths::CacheLocation).toStdU16String();

    CefInitialize(CefMainArgs(GetModuleHandle(nullptr)), settings, d->mapp, nullptr);
}

CefWebEngine::~CefWebEngine()
{
    CefShutdown();
}

CefWebEnginePage *CefWebEngine::createPage(const QUrl &url, quintptr windowId)
{
    Q_D(CefWebEngine);

    CefWindowInfo windowInfo;
    windowInfo.SetAsChild((HWND)windowId, CefRect(0, 0, INT_MAX, INT_MAX));

    CefBrowserSettings settings;
    CefBrowserHost::CreateBrowser(windowInfo, d->mclient, "about:blank", settings, nullptr, nullptr);
    auto page = new CefWebEnginePage;
    page->load(url);
    page->setProperty("windowId", QVariant::fromValue(windowId));
    connect(page, &CefWebEnginePage::destroyed, this, [this, page]() {
        Q_D(CefWebEngine);
        CefRefPtr<CefBrowser> browser = d->mbrowserPageMap.key(page);
        d->mbrowserPageMap.remove(browser);
    });
    d->mpages.append(page);
    return page;
}
