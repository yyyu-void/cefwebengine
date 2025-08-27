#include <QDebug>
#include <QSize>

#include "include/cef_browser.h"
#include "include/cef_app.h"
#include "include/cef_client.h"

#include "CefWebEngineCore/CefWebEnginePage.h"

class CefWebEngineClient;

class CefWebEnginePagePrivate
{
    Q_DECLARE_PUBLIC(CefWebEnginePage);

public:
    CefWebEnginePagePrivate(CefWebEnginePage *q);

    CefWebEnginePage *q_ptr;
    CefRefPtr<CefWebEngineClient> mclient;
    CefRefPtr<CefBrowser> mbrowser;
    QUrl murl;
    quintptr mwindowId;
    QSize mviewSize;
};

CefWebEnginePagePrivate::CefWebEnginePagePrivate(CefWebEnginePage *q)
    : q_ptr(q),
    mwindowId(0)
{
}

class CefWebEngineClient : public CefClient, public CefLifeSpanHandler
{
public:
    CefWebEngineClient(CefWebEnginePagePrivate *page);
  
    void OnAfterCreated(CefRefPtr<CefBrowser> browser) override;
    bool DoClose(CefRefPtr<CefBrowser> browser) override;
    void OnBeforeClose(CefRefPtr<CefBrowser> browser) override;

    CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override;

private:
    CefWebEnginePagePrivate *mpage;
    IMPLEMENT_REFCOUNTING(CefWebEngineClient);
};

CefWebEngineClient::CefWebEngineClient(CefWebEnginePagePrivate *page)
    : mpage(page)
{
}

void CefWebEngineClient::OnAfterCreated(CefRefPtr<CefBrowser> browser)
{
    mpage->mbrowser = browser;
    if (!mpage->murl.isEmpty())
        mpage->mbrowser->GetMainFrame()->LoadURL(mpage->murl.toString().toStdWString());

    HWND hwnd = browser->GetHost()->GetWindowHandle();
    ::SetWindowPos(hwnd, NULL, 0, 0, mpage->mviewSize.width(), mpage->mviewSize.height(), SWP_NOZORDER | SWP_NOMOVE);
    browser->GetHost()->WasResized();
}

bool CefWebEngineClient::DoClose(CefRefPtr<CefBrowser> browser)
{
    return false;
}

void CefWebEngineClient::OnBeforeClose(CefRefPtr<CefBrowser> browser)
{
    mpage->mbrowser = nullptr;
}

CefRefPtr<CefLifeSpanHandler> CefWebEngineClient::GetLifeSpanHandler()
{
    return this;
}



CefWebEnginePage::CefWebEnginePage(quintptr windowId, QObject *parent)
    : QObject(parent),
    d_ptr(new CefWebEnginePagePrivate(this))
{
    Q_D(CefWebEnginePage);
    d->mwindowId = windowId;
    d->mclient = new CefWebEngineClient(d);

    CefWindowInfo windowInfo;
    windowInfo.SetAsChild((HWND)d->mwindowId, CefRect(0, 0, INT_MAX, INT_MAX));

    CefBrowserSettings settings;
    CefBrowserHost::CreateBrowser(windowInfo, d->mclient.get(), "about:blank", settings, nullptr, nullptr);
}

CefWebEnginePage::~CefWebEnginePage()
{
}

void CefWebEnginePage::load(const QUrl &url)
{
    Q_D(CefWebEnginePage);
    d->murl = url;
    if (d->mbrowser)
        d->mbrowser->GetMainFrame()->LoadURL(url.toString().toStdWString());
}

QUrl CefWebEnginePage::url() const
{
    Q_D(const CefWebEnginePage);
    return d->murl;
}

void CefWebEnginePage::resize(const QSize &size)
{
    Q_D(CefWebEnginePage);
    d->mviewSize = size;
    if (!d->mbrowser)
        return;
    HWND hwnd = d->mbrowser->GetHost()->GetWindowHandle();
    ::SetWindowPos(hwnd, NULL, 0, 0, size.width(), size.height(), SWP_NOZORDER | SWP_NOMOVE);
    d->mbrowser->GetHost()->WasResized();
}
