#pragma once

#include <include/cef_app.h>
#include <include/cef_browser.h>
#include <include/cef_client.h>
#include <include/wrapper/cef_resource_manager.h>
#include <include/wrapper/cef_message_router.h>

#include "CefWebEngineCore/CefWebEngine.h"

#include "InternalCefClient.h"

class CefWebEnginePage;

class CefViewBrowserApp : public CefApp, public CefBrowserProcessHandler
{
public:
    CefViewBrowserApp(const QString &bridgeName);
    ~CefViewBrowserApp();

    static void RegisterCustomSchemesHandlerFactories();
    static void RegisterCustomSchemes(CefRawPtr<CefSchemeRegistrar> registrar);

    void OnBeforeCommandLineProcessing(const CefString &process_type,
        CefRefPtr<CefCommandLine> command_line) override;
    void OnRegisterCustomSchemes(CefRawPtr<CefSchemeRegistrar> registrar) override;
    CefRefPtr<CefBrowserProcessHandler> GetBrowserProcessHandler() override;
    void OnContextInitialized() override;
    void OnBeforeChildProcessLaunch(CefRefPtr<CefCommandLine> command_line) override;
    void OnScheduleMessagePumpWork(int64_t delay_ms) override;

private:
    QString mbridgeName;
    IMPLEMENT_REFCOUNTING(CefViewBrowserApp);
};

class CefWebEnginePrivate
{
    Q_DECLARE_PUBLIC(CefWebEngine);
    CefWebEngine *q_ptr;

public:
    CefWebEnginePrivate(CefWebEngine *q);

    CefRefPtr<CefViewBrowserApp> mapp;
    CefRefPtr<InternalCefClient> mclient;
    QList<CefWebEnginePage *> mpages;
    QMap<CefRefPtr<CefBrowser>, CefWebEnginePage *> mbrowserPageMap;
};