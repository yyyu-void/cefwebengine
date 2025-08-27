#include <QDebug>
#include <QSize>

#include "include/cef_browser.h"
#include "include/cef_app.h"
#include "include/cef_client.h"

#include "CefWebEngineCore/CefWebEnginePage.h"

class SimpleClient;

class CefWebEnginePagePrivate
{
    Q_DECLARE_PUBLIC(CefWebEnginePage);

public:
    CefWebEnginePagePrivate(CefWebEnginePage *q);

    CefWebEnginePage *q_ptr;
    CefRefPtr<SimpleClient> mclient;
    CefRefPtr<CefBrowser> mbrowser;
    QUrl murl;
    quintptr mwindowId;
};

CefWebEnginePagePrivate::CefWebEnginePagePrivate(CefWebEnginePage *q)
    : q_ptr(q),
    mwindowId(0)
{
}


class SimpleClient : public CefClient, public CefLifeSpanHandler
{
public:
    SimpleClient(CefWebEnginePagePrivate *page) : mpage(page) {}

    CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override
    {
        return this;
    }

    void OnAfterCreated(CefRefPtr<CefBrowser> browser) override
    {
        mpage->mbrowser = browser;
        if (!mpage->murl.isEmpty())
            mpage->mbrowser->GetMainFrame()->LoadURL(mpage->murl.toString().toStdWString());
    }

    bool DoClose(CefRefPtr<CefBrowser> browser) override
    {
        return false;
    }

    void OnBeforeClose(CefRefPtr<CefBrowser> browser) override
    {
        mpage->mbrowser = nullptr;
    }

private:
    CefWebEnginePagePrivate *mpage;
    IMPLEMENT_REFCOUNTING(SimpleClient);
};



CefWebEnginePage::CefWebEnginePage(quintptr windowId, QObject *parent)
    : QObject(parent),
    d_ptr(new CefWebEnginePagePrivate(this))
{
    Q_D(CefWebEnginePage);
    d->mwindowId = windowId;
    d->mclient = new SimpleClient(d);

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
    if (!d->mbrowser)
        return;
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
    if (!d->mbrowser)
        return;
    HWND hwnd = d->mbrowser->GetHost()->GetWindowHandle();
    ::SetWindowPos(hwnd, NULL, 0, 0, size.width(), size.height(), SWP_NOZORDER | SWP_NOMOVE);
    d->mbrowser->GetHost()->WasResized();
}
