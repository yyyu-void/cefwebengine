#include <QCoreApplication>
#include <QStandardPaths>
#include <QTimer>
#include <QThread>

#include <include/cef_app.h>
#include <include/cef_version.h>
#include <include/cef_client.h>
#include <include/wrapper/cef_message_router.h>
#include <include/wrapper/cef_resource_manager.h>
#include <algorithm>
#undef min

#include "CefWebEngineCore/CefWebEngine.h"

CefWebEngine *CefWebEngine::self = nullptr;


class SchemeHandler : public CefResourceHandler
{
public:
    SchemeHandler();

    bool Open(CefRefPtr<CefRequest> request, bool &handle_request, CefRefPtr<CefCallback> callback) override;

    void GetResponseHeaders(CefRefPtr<CefResponse> response,
        int64_t &response_length,
        CefString &redirectUrl) override;

    bool Skip(int64_t bytes_to_skip, int64_t &bytes_skipped, CefRefPtr<CefResourceSkipCallback> callback) override;

    bool Read(void *data_out,
        int bytes_to_read,
        int &bytes_read,
        CefRefPtr<CefResourceReadCallback> callback) override;

    void Cancel() override;

private:
    std::string data_;
    std::string mime_type_;
    int offset_;

private:
    IMPLEMENT_REFCOUNTING(SchemeHandler);
};

SchemeHandler::SchemeHandler()
    : offset_(0)
{
}

bool SchemeHandler::Open(CefRefPtr<CefRequest> request, bool &handle_request, CefRefPtr<CefCallback> callback)
{
    handle_request = true;

    CefString cefStrUrl = request->GetURL();
    //browserDelegate->processUrlRequest(cefStrUrl.ToString());

    data_ = "ok";
    mime_type_ = "text/html";

    return true;
}

void SchemeHandler::GetResponseHeaders(CefRefPtr<CefResponse> response, int64_t &response_length, CefString &redirectUrl)
{
    CEF_REQUIRE_IO_THREAD();
    DCHECK(!data_.empty());
    response->SetMimeType(mime_type_);
    response->SetStatus(200);
    // Set the resulting response length
    response_length = data_.length();
}

bool SchemeHandler::Skip(int64_t bytes_to_skip, int64_t &bytes_skipped, CefRefPtr<CefResourceSkipCallback> callback)
{
    bytes_skipped = 0;

    offset_ += bytes_to_skip;
    if (offset_ <= (int)data_.length()) {
        bytes_skipped = bytes_to_skip;
    }
    else {
        offset_ = (int)data_.length();
        bytes_skipped = data_.length() - offset_;
    }

    return true;
}

bool SchemeHandler::Read(void *data_out, int bytes_to_read, int &bytes_read, CefRefPtr<CefResourceReadCallback> callback)
{
    bytes_read = 0;
    if (offset_ < (int)data_.length())
    {
        // Copy the next block of data into the buffer.
        int transfer_size = std::min(bytes_to_read, static_cast<int>(data_.length() - offset_));
        memcpy(data_out, data_.c_str() + offset_, transfer_size);
        offset_ += transfer_size;
        bytes_read = transfer_size;
    }
    return bytes_read > 0;
}

void SchemeHandler::Cancel()
{
}


class SchemeHandlerFactory : public CefSchemeHandlerFactory
{
public:
    virtual CefRefPtr<CefResourceHandler> Create(CefRefPtr<CefBrowser> browser,
        CefRefPtr<CefFrame> frame,
        const CefString &scheme_name,
        CefRefPtr<CefRequest> request) override;

private:
    IMPLEMENT_REFCOUNTING(SchemeHandlerFactory);
};

CefRefPtr<CefResourceHandler> SchemeHandlerFactory::Create(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame,
    const CefString &scheme_name,
    CefRefPtr<CefRequest> request)
{
    return new SchemeHandler();
}




class CefViewBrowserApp: public CefApp, public CefBrowserProcessHandler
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

CefViewBrowserApp::CefViewBrowserApp(const QString &bridgeName)
    : mbridgeName(bridgeName)
{
}

CefViewBrowserApp::~CefViewBrowserApp()
{
}

void CefViewBrowserApp::RegisterCustomSchemesHandlerFactories()
{
    CefRegisterSchemeHandlerFactory("CefView", "", new SchemeHandlerFactory());
}

void CefViewBrowserApp::RegisterCustomSchemes(CefRawPtr<CefSchemeRegistrar> registrar)
{
    registrar->AddCustomScheme("CefView", 0);
}

void CefViewBrowserApp::OnBeforeCommandLineProcessing(const CefString &process_type, CefRefPtr<CefCommandLine> command_line)
{
}

void CefViewBrowserApp::OnRegisterCustomSchemes(CefRawPtr<CefSchemeRegistrar> registrar)
{
}

CefRefPtr<CefBrowserProcessHandler> CefViewBrowserApp::GetBrowserProcessHandler()
{
    return this;
}

void CefViewBrowserApp::OnContextInitialized()
{
    CEF_REQUIRE_UI_THREAD();
}

void CefViewBrowserApp::OnBeforeChildProcessLaunch(CefRefPtr<CefCommandLine> command_line)
{
    if (mbridgeName.isEmpty())
        mbridgeName = "CefViewClient";
    
    command_line->AppendSwitchWithValue("bridge-obj-name", mbridgeName.toStdU16String());
}

void CefViewBrowserApp::OnScheduleMessagePumpWork(int64_t delay_ms)
{
    auto delay = qMax((int64_t)0, qMin(delay_ms, 1000 / 60));
    QTimer::singleShot(delay, []() { CefDoMessageLoopWork(); });
}




class CefWebEnginePrivate
{
    Q_DECLARE_PUBLIC(CefWebEngine);
    CefWebEngine *q_ptr;

public:
    CefWebEnginePrivate(CefWebEngine *q);

    CefRefPtr<CefViewBrowserApp> mapp;
};

CefWebEnginePrivate::CefWebEnginePrivate(CefWebEngine *q)
    : q_ptr(q)
{
}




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

    d->mapp = new CefViewBrowserApp("CefWebEngine");

    CefInitialize(CefMainArgs(GetModuleHandle(nullptr)), settings, d->mapp, nullptr);
}

CefWebEngine::~CefWebEngine()
{
    CefShutdown();
}

