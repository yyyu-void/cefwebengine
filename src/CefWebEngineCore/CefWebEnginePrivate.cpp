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
        int transfer_size = min(bytes_to_read, static_cast<int>(data_.length() - offset_));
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


CefWebEnginePrivate::CefWebEnginePrivate(CefWebEngine *q)
    : q_ptr(q),
    mapp(new CefViewBrowserApp("CefWebEngine")),
    mclient(new InternalCefClient(this))
{
}





