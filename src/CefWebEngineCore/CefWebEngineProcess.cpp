#include "include/cef_browser.h"
#include "include/cef_app.h"
#include "include/cef_client.h"

#include "CefWebEngineCore/CefWebEngineProcess.h"

CefWebEngineProcess::CefWebEngineProcess(QObject *parent)
    : QObject(parent)
{
}

int CefWebEngineProcess::run(int argc, char *argv [])
{
    CefMainArgs main_args(argc, argv);

    CefRefPtr<CefApp> app;
    CefRefPtr<CefCommandLine> command_line = CefCommandLine::CreateCommandLine();
    command_line->InitFromArgv(argc, argv);
    auto process_type = CefViewAppBase::GetProcessType(command_line);
    if (process_type == CefViewAppBase::RendererProcess || process_type == CefViewAppBase::ZygoteProcess) {
        auto bridge_name = CefViewAppBase::GetBridgeObjectName(command_line);
        app = new CefViewRenderApp(bridge_name);
    }
    else if (process_type == CefViewAppBase::OtherProcess) {
        app = new CefViewOtherApp();
    }
    else {
        return 1;
    }

    return CefExecuteProcess(main_args, app, nullptr);
}
