#include <QDebug>
#include <QSize>
#include <QMutex>

#include <include/cef_browser.h>
#include <include/cef_app.h>
#include <include/cef_client.h>
#include <include/wrapper/cef_message_router.h>
#include <include/wrapper/cef_resource_manager.h>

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

class CefViewQueryHandler
    : public CefBaseRefCounted
    , public CefMessageRouterBrowserSide::Handler
{
    IMPLEMENT_REFCOUNTING(CefViewQueryHandler);

public:
    CefViewQueryHandler();
    ~CefViewQueryHandler();

    bool OnQuery(CefRefPtr<CefBrowser> browser,
        CefRefPtr<CefFrame> frame,
        int64_t query_id,
        const CefString &request,
        bool persistent,
        CefRefPtr<Callback> callback) override;

    void OnQueryCanceled(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, int64_t query_id) override;

    bool Response(int64_t query, bool success, const CefString &response, int error);

private:
    QMap<int64_t, CefRefPtr<Callback>> mcallbacks;
    QMutex mmutex;
};

CefViewQueryHandler::CefViewQueryHandler()
{
}

CefViewQueryHandler::~CefViewQueryHandler()
{
}

bool CefViewQueryHandler::OnQuery(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame,
    int64_t query_id,
    const CefString &request,
    bool persistent,
    CefRefPtr<Callback> callback)
{
    mmutex.lock();
    mcallbacks[query_id] = callback;
    mmutex.unlock();

    int browserId = browser->GetIdentifier();
    QString req = QString::fromStdU16String(request.ToString16());
    //emit pCefViewPrivate_->q_ptr->cefQueryRequest(browserId, frameId, QCefQuery(req, query_id));

    return true;
}

void CefViewQueryHandler::OnQueryCanceled(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, int64_t query_id)
{
    mmutex.lock();
    auto it = mcallbacks.find(query_id);
    if (it != mcallbacks.end())
        mcallbacks.erase(it);

    mmutex.unlock();
}

bool CefViewQueryHandler::Response(int64_t query, bool success, const CefString &response, int error)
{
    CefRefPtr<Callback> cb;
    mmutex.lock();
    auto it = mcallbacks.find(query);
    if (it != mcallbacks.end()) {
        cb = it.value();
        mcallbacks.erase(it);
    }
    mmutex.unlock();

    if (!cb)
        return false;

    if (success)
        cb->Success(response);
    else
        cb->Failure(error, response);

    return true;
}





class CefWebEngineClient : public CefClient
    , public CefContextMenuHandler
    , public CefDialogHandler
    , public CefDisplayHandler
    , public CefDownloadHandler
    , public CefDragHandler
    , public CefFocusHandler
    , public CefJSDialogHandler
    , public CefKeyboardHandler
    , public CefLifeSpanHandler
    , public CefLoadHandler
    , public CefRequestHandler
    , public CefResourceRequestHandler
    , public CefRenderHandler
{
public:
    CefWebEngineClient(CefWebEnginePagePrivate *page);

public:
    CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override;
    bool OnBeforePopup(CefRefPtr<CefBrowser> browser,
        CefRefPtr<CefFrame> frame,
        const CefString &target_url,
        const CefString &target_frame_name,
        CefLifeSpanHandler::WindowOpenDisposition target_disposition,
        bool user_gesture,
        const CefPopupFeatures &popupFeatures,
        CefWindowInfo &windowInfo,
        CefRefPtr<CefClient> &client,
        CefBrowserSettings &settings,
        CefRefPtr<CefDictionaryValue> &extra_info,
        bool *no_javascript_access) override;
    void OnAfterCreated(CefRefPtr<CefBrowser> browser) override;
    bool DoClose(CefRefPtr<CefBrowser> browser) override;
    void OnBeforeClose(CefRefPtr<CefBrowser> browser) override;

public:
    CefRefPtr<CefContextMenuHandler> GetContextMenuHandler() override;
    void OnBeforeContextMenu(CefRefPtr<CefBrowser> browser,
        CefRefPtr<CefFrame> frame,
        CefRefPtr<CefContextMenuParams> params,
        CefRefPtr<CefMenuModel> model) override;
    bool RunContextMenu(CefRefPtr<CefBrowser> browser,
        CefRefPtr<CefFrame> frame,
        CefRefPtr<CefContextMenuParams> params,
        CefRefPtr<CefMenuModel> model,
        CefRefPtr<CefRunContextMenuCallback> callback) override;
    bool OnContextMenuCommand(CefRefPtr<CefBrowser> browser,
        CefRefPtr<CefFrame> frame,
        CefRefPtr<CefContextMenuParams> params,
        int command_id,
        EventFlags event_flags) override;
    void OnContextMenuDismissed(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame) override;

public:
    CefRefPtr<CefDialogHandler> GetDialogHandler() override;
    bool OnFileDialog(CefRefPtr<CefBrowser> browser,
        FileDialogMode mode,
        const CefString &title,
        const CefString &default_file_path,
        const std::vector<CefString> &accept_filters,
        CefRefPtr<CefFileDialogCallback> callback) override;

public:
    CefRefPtr<CefDisplayHandler> GetDisplayHandler() override;
    void OnAddressChange(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const CefString &url) override;
    void OnTitleChange(CefRefPtr<CefBrowser> browser, const CefString &title) override;
    void OnFaviconURLChange(CefRefPtr<CefBrowser> browser, const std::vector<CefString> &icon_urls) override;
    void OnFullscreenModeChange(CefRefPtr<CefBrowser> browser, bool fullscreen) override;
    bool OnTooltip(CefRefPtr<CefBrowser> browser, CefString &text) override;
    void OnStatusMessage(CefRefPtr<CefBrowser> browser, const CefString &value) override;
    bool OnConsoleMessage(CefRefPtr<CefBrowser> browser,
        cef_log_severity_t level,
        const CefString &message,
        const CefString &source,
        int line) override;
    bool OnAutoResize(CefRefPtr<CefBrowser> browser, const CefSize &new_size) override;
    void OnLoadingProgressChange(CefRefPtr<CefBrowser> browser, double progress) override;
    bool OnCursorChange(CefRefPtr<CefBrowser> browser,
        CefCursorHandle cursor,
        cef_cursor_type_t type,
        const CefCursorInfo &custom_cursor_info) override;

public:
    CefRefPtr<CefKeyboardHandler> GetKeyboardHandler() override;
    bool OnPreKeyEvent(CefRefPtr<CefBrowser> browser,
        const CefKeyEvent &event,
        CefEventHandle os_event,
        bool *is_keyboard_shortcut) override;
    bool OnKeyEvent(CefRefPtr<CefBrowser> browser, const CefKeyEvent &event, CefEventHandle os_event) override;

public:
    CefRefPtr<CefLoadHandler> GetLoadHandler() override;
    void OnLoadingStateChange(CefRefPtr<CefBrowser> browser,
        bool isLoading,
        bool canGoBack,
        bool canGoForward) override;
    void OnLoadStart(CefRefPtr<CefBrowser> browser,
        CefRefPtr<CefFrame> frame,
        TransitionType transition_type) override;
    void OnLoadEnd(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, int httpStatusCode) override;
    void OnLoadError(CefRefPtr<CefBrowser> browser,
        CefRefPtr<CefFrame> frame,
        ErrorCode errorCode,
        const CefString &errorText,
        const CefString &failedUrl) override;

public:
    CefRefPtr<CefRenderHandler> GetRenderHandler() override;
    CefRefPtr<CefAccessibilityHandler> GetAccessibilityHandler() override;
    bool GetRootScreenRect(CefRefPtr<CefBrowser> browser, CefRect &rect) override;
    void GetViewRect(CefRefPtr<CefBrowser> browser, CefRect &rect) override;
    bool GetScreenPoint(CefRefPtr<CefBrowser> browser, int viewX, int viewY, int &screenX, int &screenY) override;
    bool GetScreenInfo(CefRefPtr<CefBrowser> browser, CefScreenInfo &screen_info) override;
    void OnPopupShow(CefRefPtr<CefBrowser> browser, bool show) override;
    void OnPopupSize(CefRefPtr<CefBrowser> browser, const CefRect &rect) override;
    void OnPaint(CefRefPtr<CefBrowser> browser,
        PaintElementType type,
        const RectList &dirtyRects,
        const void *buffer,
        int width,
        int height) override;
    void OnAcceleratedPaint(CefRefPtr<CefBrowser> browser,
        PaintElementType type,
        const RectList &dirtyRects,
        void *shared_handle) override;
    bool StartDragging(CefRefPtr<CefBrowser> browser,
        CefRefPtr<CefDragData> drag_data,
        CefRenderHandler::DragOperationsMask allowed_ops,
        int x,
        int y) override;
    void UpdateDragCursor(CefRefPtr<CefBrowser> browser, DragOperation operation) override;
    void OnScrollOffsetChanged(CefRefPtr<CefBrowser> browser, double x, double y) override;
    void OnImeCompositionRangeChanged(CefRefPtr<CefBrowser> browser,
        const CefRange &selected_range,
        const RectList &character_bounds) override;
    void OnTextSelectionChanged(CefRefPtr<CefBrowser> browser,
        const CefString &selected_text,
        const CefRange &selected_range) override;
    void OnVirtualKeyboardRequested(CefRefPtr<CefBrowser> browser, TextInputMode input_mode) override;

public:
    CefRefPtr<CefRequestHandler> GetRequestHandler() override;
    bool OnBeforeBrowse(CefRefPtr<CefBrowser> browser,
        CefRefPtr<CefFrame> frame,
        CefRefPtr<CefRequest> request,
        bool user_gesture,
        bool is_redirect) override;

    bool OnOpenURLFromTab(CefRefPtr<CefBrowser> browser,
        CefRefPtr<CefFrame> frame,
        const CefString &target_url,
        CefRequestHandler::WindowOpenDisposition target_disposition,
        bool user_gesture) override;
#if CEF_VERSION_MAJOR > 91 && CEF_VERSION_MAJOR < 110
    bool OnQuotaRequest(CefRefPtr<CefBrowser> browser,
        const CefString &origin_url,
        int64 new_size,
        CefRefPtr<CefCallback> callback) override;
#endif

    void OnRenderProcessTerminated(CefRefPtr<CefBrowser> browser, TerminationStatus status) override;

public:
    CefRefPtr<CefResourceRequestHandler> GetResourceRequestHandler(CefRefPtr<CefBrowser> browser,
        CefRefPtr<CefFrame> frame,
        CefRefPtr<CefRequest> request,
        bool is_navigation,
        bool is_download,
        const CefString &request_initiator,
        bool &disable_default_handling) override;

    ReturnValue OnBeforeResourceLoad(CefRefPtr<CefBrowser> browser,
        CefRefPtr<CefFrame> frame,
        CefRefPtr<CefRequest> request,
        CefRefPtr<CefCallback> callback) override;

    CefRefPtr<CefResourceHandler> GetResourceHandler(CefRefPtr<CefBrowser> browser,
        CefRefPtr<CefFrame> frame,
        CefRefPtr<CefRequest> request) override;

    void OnProtocolExecution(CefRefPtr<CefBrowser> browser,
        CefRefPtr<CefFrame> frame,
        CefRefPtr<CefRequest> request,
        bool &allow_os_execution) override;

public:
    CefRefPtr<CefDownloadHandler> GetDownloadHandler() override;
    void OnBeforeDownload(CefRefPtr<CefBrowser> browser,
        CefRefPtr<CefDownloadItem> download_item,
        const CefString &suggested_name,
        CefRefPtr<CefBeforeDownloadCallback> callback) override;

    void OnDownloadUpdated(CefRefPtr<CefBrowser> browser,
        CefRefPtr<CefDownloadItem> download_item,
        CefRefPtr<CefDownloadItemCallback> callback) override;

private:
    CefWebEnginePagePrivate *mpage;

    CefRefPtr<CefApp> app_;
    CefMessageRouterConfig message_router_config_;
    CefRefPtr<CefViewQueryHandler> cefquery_handler_;
    CefRefPtr<CefMessageRouterBrowserSide> message_router_;
    CefRefPtr<CefResourceManager> resource_manager_;

    IMPLEMENT_REFCOUNTING(CefWebEngineClient);
};

CefWebEngineClient::CefWebEngineClient(CefWebEnginePagePrivate *page)
    : mpage(page)
    , resource_manager_(new CefResourceManager)
{
    message_router_config_.js_query_function = "CefViewQuery";
    message_router_config_.js_cancel_function = "CefViewQueryCancel";
}

CefRefPtr<CefLifeSpanHandler> CefWebEngineClient::GetLifeSpanHandler()
{
    return this;
}

bool CefWebEngineClient::OnBeforePopup(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame,
    const CefString &target_url, const CefString &target_frame_name,
    CefLifeSpanHandler::WindowOpenDisposition target_disposition, bool user_gesture,
    const CefPopupFeatures &popupFeatures, CefWindowInfo &windowInfo, CefRefPtr<CefClient> &client,
    CefBrowserSettings &settings, CefRefPtr<CefDictionaryValue> &extra_info, bool *no_javascript_access)
{
    return false;
}

void CefWebEngineClient::OnAfterCreated(CefRefPtr<CefBrowser> browser)
{
    mpage->mbrowser = browser;
    if (!mpage->murl.isEmpty())
        mpage->mbrowser->GetMainFrame()->LoadURL(mpage->murl.toString().toStdWString());

    HWND hwnd = browser->GetHost()->GetWindowHandle();
    ::SetWindowPos(hwnd, NULL, 0, 0, mpage->mviewSize.width(), mpage->mviewSize.height(), SWP_NOZORDER | SWP_NOMOVE);
    browser->GetHost()->WasResized();

    message_router_ = CefMessageRouterBrowserSide::Create(message_router_config_);

    cefquery_handler_ = new CefViewQueryHandler;
    message_router_->AddHandler(cefquery_handler_.get(), false);
}

bool CefWebEngineClient::DoClose(CefRefPtr<CefBrowser> browser)
{
    return false;
}

void CefWebEngineClient::OnBeforeClose(CefRefPtr<CefBrowser> browser)
{
    message_router_->OnBeforeClose(browser);
    message_router_->RemoveHandler(cefquery_handler_.get());
    message_router_ = nullptr;
    cefquery_handler_ = nullptr;
    mpage->mbrowser = nullptr;
}

CefRefPtr<CefContextMenuHandler> CefWebEngineClient::GetContextMenuHandler()
{
    return this;
}

void CefWebEngineClient::OnBeforeContextMenu(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, CefRefPtr<CefContextMenuParams> params, CefRefPtr<CefMenuModel> model)
{
}

bool CefWebEngineClient::RunContextMenu(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, CefRefPtr<CefContextMenuParams> params, CefRefPtr<CefMenuModel> model, CefRefPtr<CefRunContextMenuCallback> callback)
{
    return false;
}

bool CefWebEngineClient::OnContextMenuCommand(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, CefRefPtr<CefContextMenuParams> params, int command_id, EventFlags event_flags)
{
    return false;
}

void CefWebEngineClient::OnContextMenuDismissed(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame)
{
}

CefRefPtr<CefDialogHandler> CefWebEngineClient::GetDialogHandler()
{
    return CefRefPtr<CefDialogHandler>();
}

bool CefWebEngineClient::OnFileDialog(CefRefPtr<CefBrowser> browser,
    FileDialogMode mode, const CefString &title, const CefString &default_file_path,
    const std::vector<CefString> &accept_filters, CefRefPtr<CefFileDialogCallback> callback)
{
    return false;
}

CefRefPtr<CefDisplayHandler> CefWebEngineClient::GetDisplayHandler()
{
    return CefRefPtr<CefDisplayHandler>();
}

void CefWebEngineClient::OnAddressChange(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const CefString &url)
{
}

void CefWebEngineClient::OnTitleChange(CefRefPtr<CefBrowser> browser, const CefString &title)
{
    emit mpage->q_ptr->titleChanged(QString::fromStdWString(title));
}

void CefWebEngineClient::OnFaviconURLChange(CefRefPtr<CefBrowser> browser, const std::vector<CefString> &icon_urls)
{
}

void CefWebEngineClient::OnFullscreenModeChange(CefRefPtr<CefBrowser> browser, bool fullscreen)
{
    emit mpage->q_ptr->fullScreenRequested(fullscreen);
}

bool CefWebEngineClient::OnTooltip(CefRefPtr<CefBrowser> browser, CefString &text)
{
    return false;
}

void CefWebEngineClient::OnStatusMessage(CefRefPtr<CefBrowser> browser, const CefString &value)
{
}

bool CefWebEngineClient::OnConsoleMessage(CefRefPtr<CefBrowser> browser,
    cef_log_severity_t level, const CefString &message, const CefString &source, int line)
{
    return false;
}

bool CefWebEngineClient::OnAutoResize(CefRefPtr<CefBrowser> browser, const CefSize &new_size)
{
    return false;
}

void CefWebEngineClient::OnLoadingProgressChange(CefRefPtr<CefBrowser> browser, double progress)
{
    emit mpage->q_ptr->loadProgressChanged(static_cast<int>(progress * 100));
}

bool CefWebEngineClient::OnCursorChange(CefRefPtr<CefBrowser> browser,
    CefCursorHandle cursor, cef_cursor_type_t type, const CefCursorInfo &custom_cursor_info)
{
    return false;
}

CefRefPtr<CefKeyboardHandler> CefWebEngineClient::GetKeyboardHandler()
{
    return CefRefPtr<CefKeyboardHandler>();
}

bool CefWebEngineClient::OnPreKeyEvent(CefRefPtr<CefBrowser> browser,
    const CefKeyEvent &event, CefEventHandle os_event, bool *is_keyboard_shortcut)
{
    return false;
}

bool CefWebEngineClient::OnKeyEvent(CefRefPtr<CefBrowser> browser,
    const CefKeyEvent &event, CefEventHandle os_event)
{
    return false;
}

CefRefPtr<CefLoadHandler> CefWebEngineClient::GetLoadHandler()
{
    return CefRefPtr<CefLoadHandler>();
}

void CefWebEngineClient::OnLoadingStateChange(CefRefPtr<CefBrowser> browser,
    bool isLoading, bool canGoBack, bool canGoForward)
{
}

void CefWebEngineClient::OnLoadStart(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, TransitionType transition_type)
{
}

void CefWebEngineClient::OnLoadEnd(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, int httpStatusCode)
{
    emit mpage->q_ptr->loadFinished(true);
}

void CefWebEngineClient::OnLoadError(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, ErrorCode errorCode, const CefString &errorText, const CefString &failedUrl)
{
}

CefRefPtr<CefRenderHandler> CefWebEngineClient::GetRenderHandler()
{
    return CefRefPtr<CefRenderHandler>();
}

CefRefPtr<CefAccessibilityHandler> CefWebEngineClient::GetAccessibilityHandler()
{
    return CefRefPtr<CefAccessibilityHandler>();
}

bool CefWebEngineClient::GetRootScreenRect(CefRefPtr<CefBrowser> browser, CefRect &rect)
{
    return false;
}

void CefWebEngineClient::GetViewRect(CefRefPtr<CefBrowser> browser, CefRect &rect)
{
}

bool CefWebEngineClient::GetScreenPoint(CefRefPtr<CefBrowser> browser, int viewX, int viewY, int &screenX, int &screenY)
{
    return false;
}

bool CefWebEngineClient::GetScreenInfo(CefRefPtr<CefBrowser> browser, CefScreenInfo &screen_info)
{
    return false;
}

void CefWebEngineClient::OnPopupShow(CefRefPtr<CefBrowser> browser, bool show)
{
}

void CefWebEngineClient::OnPopupSize(CefRefPtr<CefBrowser> browser, const CefRect &rect)
{
}

void CefWebEngineClient::OnPaint(CefRefPtr<CefBrowser> browser,
    PaintElementType type, const RectList &dirtyRects, const void *buffer, int width, int height)
{
}

void CefWebEngineClient::OnAcceleratedPaint(CefRefPtr<CefBrowser> browser,
    PaintElementType type, const RectList &dirtyRects, void *shared_handle)
{
}

bool CefWebEngineClient::StartDragging(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefDragData> drag_data, CefRenderHandler::DragOperationsMask allowed_ops, int x, int y)
{
    return false;
}

void CefWebEngineClient::UpdateDragCursor(CefRefPtr<CefBrowser> browser, DragOperation operation)
{
}

void CefWebEngineClient::OnScrollOffsetChanged(CefRefPtr<CefBrowser> browser, double x, double y)
{
}

void CefWebEngineClient::OnImeCompositionRangeChanged(CefRefPtr<CefBrowser> browser, const CefRange &selected_range, const RectList &character_bounds)
{
}

void CefWebEngineClient::OnTextSelectionChanged(CefRefPtr<CefBrowser> browser, const CefString &selected_text, const CefRange &selected_range)
{
}

void CefWebEngineClient::OnVirtualKeyboardRequested(CefRefPtr<CefBrowser> browser, TextInputMode input_mode)
{
}

CefRefPtr<CefRequestHandler> CefWebEngineClient::GetRequestHandler()
{
    return this;
}

bool CefWebEngineClient::OnBeforeBrowse(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, CefRefPtr<CefRequest> request, bool user_gesture, bool is_redirect)
{
    CEF_REQUIRE_UI_THREAD();

    message_router_->OnBeforeBrowse(browser, frame);
    return false;
}

bool CefWebEngineClient::OnOpenURLFromTab(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, const CefString &target_url, CefRequestHandler::WindowOpenDisposition target_disposition, bool user_gesture)
{
    CEF_REQUIRE_UI_THREAD();
    return false;
}

void CefWebEngineClient::OnRenderProcessTerminated(CefRefPtr<CefBrowser> browser, TerminationStatus status)
{
    CEF_REQUIRE_UI_THREAD();
    message_router_->OnRenderProcessTerminated(browser);

    if (browser) {
        CefString url = browser->GetMainFrame()->GetURL();
        if (!url.empty()) {
            browser->GetMainFrame()->LoadURL(url);
        }
    }
}

CefRefPtr<CefResourceRequestHandler> CefWebEngineClient::GetResourceRequestHandler(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, CefRefPtr<CefRequest> request, bool is_navigation, bool is_download, const CefString &request_initiator, bool &disable_default_handling)
{
    return this;
}

CefResourceRequestHandler::ReturnValue CefWebEngineClient::OnBeforeResourceLoad(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, CefRefPtr<CefRequest> request, CefRefPtr<CefCallback> callback)
{
    auto url = request->GetURL().ToString();
    return resource_manager_->OnBeforeResourceLoad(browser, frame, request, callback);
}

CefRefPtr<CefResourceHandler> CefWebEngineClient::GetResourceHandler(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, CefRefPtr<CefRequest> request)
{
    return resource_manager_->GetResourceHandler(browser, frame, request);
}

void CefWebEngineClient::OnProtocolExecution(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, CefRefPtr<CefRequest> request, bool &allow_os_execution)
{
}

CefRefPtr<CefDownloadHandler> CefWebEngineClient::GetDownloadHandler()
{
    return this;
}

void CefWebEngineClient::OnBeforeDownload(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefDownloadItem> download_item, const CefString &suggested_name, CefRefPtr<CefBeforeDownloadCallback> callback)
{
}

void CefWebEngineClient::OnDownloadUpdated(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefDownloadItem> download_item, CefRefPtr<CefDownloadItemCallback> callback)
{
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
    Q_D(CefWebEnginePage);
    if (d->mbrowser)
    {
        d->mbrowser->StopLoad();
        d->mbrowser->GetHost()->CloseBrowser(true);
        d->mbrowser = nullptr;
    }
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
