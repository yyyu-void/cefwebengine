#include <QTimer>

#include <algorithm>

#include "CefWebEnginePrivate.h"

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
    std::string mdata;
    std::string mmimeType;
    int moffset;

private:
    IMPLEMENT_REFCOUNTING(SchemeHandler);
};

SchemeHandler::SchemeHandler()
    : moffset(0)
{
}

bool SchemeHandler::Open(CefRefPtr<CefRequest> request, bool &handle_request, CefRefPtr<CefCallback> callback)
{
    handle_request = true;

    mdata = "ok";
    mmimeType = "text/html";

    return true;
}

void SchemeHandler::GetResponseHeaders(CefRefPtr<CefResponse> response, int64_t &response_length, CefString &redirectUrl)
{
    CEF_REQUIRE_IO_THREAD();
    DCHECK(!mdata.empty());
    response->SetMimeType(mmimeType);
    response->SetStatus(200);
    response_length = mdata.length();
}

bool SchemeHandler::Skip(int64_t bytes_to_skip, int64_t &bytes_skipped, CefRefPtr<CefResourceSkipCallback> callback)
{
    bytes_skipped = 0;

    moffset += bytes_to_skip;
    if (moffset <= (int)mdata.length()) {
        bytes_skipped = bytes_to_skip;
    }
    else {
        moffset = (int)mdata.length();
        bytes_skipped = mdata.length() - moffset;
    }

    return true;
}

bool SchemeHandler::Read(void *data_out, int bytes_to_read, int &bytes_read, CefRefPtr<CefResourceReadCallback> callback)
{
    bytes_read = 0;
    if (moffset < (int)mdata.length())
    {
        int transfer_size = min(bytes_to_read, static_cast<int>(mdata.length() - moffset));
        memcpy(data_out, mdata.c_str() + moffset, transfer_size);
        moffset += transfer_size;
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
        mbridgeName = "CefWebEngine";

    command_line->AppendSwitchWithValue("bridge-obj-name", mbridgeName.toStdU16String());
}

void CefViewBrowserApp::OnScheduleMessagePumpWork(int64_t delay_ms)
{
    int64_t delay = qMax((int64_t)0, qMin(delay_ms, 1000 / 60));
    QTimer::singleShot(delay, []() { CefDoMessageLoopWork(); });
}


CefWebEnginePrivate::CefWebEnginePrivate(CefWebEngine *q)
    : q_ptr(q),
    mapp(new CefViewBrowserApp("CefWebEngine")),
    mclient(new InternalCefClient(this))
{
}





