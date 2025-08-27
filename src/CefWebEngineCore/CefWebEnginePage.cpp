#include <QDebug>

#include "include/cef_browser.h"
#include "include/cef_app.h"
#include "include/cef_client.h"

#include "CefWebEngineCore/CefWebEnginePage.h"


class SimpleClient : public CefClient, public CefLifeSpanHandler
{
public:
    SimpleClient() {}
    CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override { return this; }

    // CefLifeSpanHandler
    void OnAfterCreated(CefRefPtr<CefBrowser> browser) override
    {
        m_browser = browser;
    }

    bool DoClose(CefRefPtr<CefBrowser> browser) override
    {
        return true;
    }

    void OnBeforeClose(CefRefPtr<CefBrowser> browser) override
    {
        m_browser = nullptr;
    }

    CefRefPtr<CefBrowser> browser() const { return m_browser; }

private:
    CefRefPtr<CefBrowser> m_browser;
    IMPLEMENT_REFCOUNTING(SimpleClient);
};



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



CefWebEnginePage::CefWebEnginePage(quintptr windowId, QObject *parent)
    : QObject(parent),
    d_ptr(new CefWebEnginePagePrivate(this))
{
    Q_D(CefWebEnginePage);
    d->mwindowId = windowId;
}

CefWebEnginePage::~CefWebEnginePage()
{
}

void CefWebEnginePage::load(const QUrl &url)
{
    Q_D(CefWebEnginePage);

    d->murl = url;

    CefWindowInfo windowInfo;
#if defined(_WIN32)
    windowInfo.SetAsChild((HWND)d->mwindowId, CefRect(0, 0, 800, 600));
#endif

    d->mclient = new SimpleClient;

    CefBrowserSettings settings;
    CefBrowserHost::CreateBrowser(windowInfo, d->mclient.get(), url.toString().toStdU16String(), settings, nullptr, nullptr);
    d->mbrowser = d->mclient->browser();
}

QUrl CefWebEnginePage::url() const
{
    Q_D(const CefWebEnginePage);
    return d->murl;
}

void CefWebEnginePage::resize(const QSize &size)
{
}
