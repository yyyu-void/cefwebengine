#include <QSize>
#include <QDebug>
#include <QVariant>
#include <QRect>

#include <include/wrapper/cef_resource_manager.h>

#include "CefWebEngineCore/CefWebEngine.h"
#include "CefWebEngineCore/CefWebEnginePage.h"

#include "InternalCefClient.h"
#include "CefWebEnginePrivate.h"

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

    // int browserId = browser->GetIdentifier();
    // QString req = QString::fromStdU16String(request.ToString16());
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



InternalCefClient::InternalCefClient(CefWebEnginePrivate *webEngine)
    : mresourceManager(new CefResourceManager),
    mwebEngine(webEngine)
{
    mmessageRouterConfig.js_query_function = "CefViewQuery";
    mmessageRouterConfig.js_cancel_function = "CefViewQueryCancel";

    mmessageRouter = CefMessageRouterBrowserSide::Create(mmessageRouterConfig);
    mcefqueryHandler = new CefViewQueryHandler;
    mmessageRouter->AddHandler(mcefqueryHandler.get(), false);
}

InternalCefClient::~InternalCefClient()
{
    mmessageRouter->RemoveHandler(mcefqueryHandler.get());
    mmessageRouter = nullptr;
    mcefqueryHandler = nullptr;
}

CefRefPtr<CefLifeSpanHandler> InternalCefClient::GetLifeSpanHandler()
{
    return this;
}

bool InternalCefClient::OnBeforePopup(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame,
    const CefString &target_url, const CefString &target_frame_name,
    CefLifeSpanHandler::WindowOpenDisposition target_disposition, bool user_gesture,
    const CefPopupFeatures &popupFeatures, CefWindowInfo &windowInfo, CefRefPtr<CefClient> &client,
    CefBrowserSettings &settings, CefRefPtr<CefDictionaryValue> &extra_info, bool *no_javascript_access)
{
    CEF_REQUIRE_UI_THREAD();

    bool disableJSAccess = no_javascript_access ? *no_javascript_access : false;
    bool cancel = true;

    QUrl url = QString::fromStdString(target_url);
    QString name = QString::fromStdString(target_frame_name);
    auto rect = QRect(windowInfo.bounds.x, windowInfo.bounds.y, windowInfo.bounds.width, windowInfo.bounds.height);

    if (rect.width() <= 0)
        rect.setWidth(800);
    if (rect.height() <= 0)
        rect.setHeight(600);
    
    if (target_disposition == CefLifeSpanHandler::WindowOpenDisposition::WOD_NEW_POPUP) {
        
    }
    else
    {

    }

    quintptr targetWindow = (quintptr)GetParent(browser->GetHost()->GetWindowHandle());
    if (CefWebEnginePage *page = findPage(targetWindow))
    {
        CefWebEnginePage *newPage = nullptr;
        emit page->newWindowRequested(url, &newPage);
        if (newPage)
        {
            quintptr parent = newPage->property("windowId").value<quintptr>();
            windowInfo.SetAsChild((HWND)parent, windowInfo.bounds);
            emit newPage->titleChanged(name);
            cancel = false;
        }
    }

    if (no_javascript_access)
        *no_javascript_access = disableJSAccess;

    return cancel;
}

void InternalCefClient::OnAfterCreated(CefRefPtr<CefBrowser> browser)
{
    quintptr browserParentWindow = (quintptr)GetParent(browser->GetHost()->GetWindowHandle());
    if (browserParentWindow == 0)
        return;

    if (!mwebEngine->mbrowserPageMap.contains(browser))
    {
        if (CefWebEnginePage *page = findPage(browserParentWindow))
        {
            mwebEngine->mbrowserPageMap[browser] = page;
            page->setBrowser(browser.get());
            page->resize(page->size());
            page->reload();
        }
    }
}

bool InternalCefClient::DoClose(CefRefPtr<CefBrowser> browser)
{
    return false;
}

void InternalCefClient::OnBeforeClose(CefRefPtr<CefBrowser> browser)
{
    mmessageRouter->OnBeforeClose(browser);
}

CefRefPtr<CefContextMenuHandler> InternalCefClient::GetContextMenuHandler()
{
    return this;
}

void InternalCefClient::OnBeforeContextMenu(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, CefRefPtr<CefContextMenuParams> params, CefRefPtr<CefMenuModel> model)
{
}

bool InternalCefClient::RunContextMenu(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, CefRefPtr<CefContextMenuParams> params, CefRefPtr<CefMenuModel> model, CefRefPtr<CefRunContextMenuCallback> callback)
{
    return false;
}

bool InternalCefClient::OnContextMenuCommand(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, CefRefPtr<CefContextMenuParams> params, int command_id, EventFlags event_flags)
{
    return false;
}

void InternalCefClient::OnContextMenuDismissed(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame)
{
}

CefRefPtr<CefDialogHandler> InternalCefClient::GetDialogHandler()
{
    return CefRefPtr<CefDialogHandler>();
}

bool InternalCefClient::OnFileDialog(CefRefPtr<CefBrowser> browser,
    FileDialogMode mode, const CefString &title, const CefString &default_file_path,
    const std::vector<CefString> &accept_filters, CefRefPtr<CefFileDialogCallback> callback)
{
    return false;
}

CefRefPtr<CefDisplayHandler> InternalCefClient::GetDisplayHandler()
{
    return CefRefPtr<CefDisplayHandler>();
}

void InternalCefClient::OnAddressChange(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const CefString &url)
{
    if (CefWebEnginePage *page = mwebEngine->mbrowserPageMap.value(browser))
        emit page->urlChanged(QString::fromStdString(url));
}

void InternalCefClient::OnTitleChange(CefRefPtr<CefBrowser> browser, const CefString &title)
{
    if (CefWebEnginePage *page = mwebEngine->mbrowserPageMap.value(browser))
        page->setTitle(QString::fromStdString(title));
}

void InternalCefClient::OnFaviconURLChange(CefRefPtr<CefBrowser> browser, const std::vector<CefString> &icon_urls)
{
    QList<QUrl> urls;
    for (auto &iconUrl : icon_urls)
        urls.append(QString::fromStdString(iconUrl.ToString()));

    if (CefWebEnginePage *page = mwebEngine->mbrowserPageMap.value(browser))
        emit page->faviconUrlChanged(urls);
}

void InternalCefClient::OnFullscreenModeChange(CefRefPtr<CefBrowser> browser, bool fullscreen)
{
    if (CefWebEnginePage *page = mwebEngine->mbrowserPageMap.value(browser))
        emit page->fullScreenRequested(fullscreen);
}

bool InternalCefClient::OnTooltip(CefRefPtr<CefBrowser> browser, CefString &text)
{
    return false;
}

void InternalCefClient::OnStatusMessage(CefRefPtr<CefBrowser> browser, const CefString &value)
{
}

bool InternalCefClient::OnConsoleMessage(CefRefPtr<CefBrowser> browser,
    cef_log_severity_t level, const CefString &message, const CefString &source, int line)
{
    return false;
}

bool InternalCefClient::OnAutoResize(CefRefPtr<CefBrowser> browser, const CefSize &new_size)
{
    return false;
}

void InternalCefClient::OnLoadingProgressChange(CefRefPtr<CefBrowser> browser, double progress)
{
    if (CefWebEnginePage *page = mwebEngine->mbrowserPageMap.value(browser))
        emit page->loadProgressChanged(static_cast<int>(progress * 100));
}

bool InternalCefClient::OnCursorChange(CefRefPtr<CefBrowser> browser,
    CefCursorHandle cursor, cef_cursor_type_t type, const CefCursorInfo &custom_cursor_info)
{
    return false;
}

CefRefPtr<CefKeyboardHandler> InternalCefClient::GetKeyboardHandler()
{
    return CefRefPtr<CefKeyboardHandler>();
}

bool InternalCefClient::OnPreKeyEvent(CefRefPtr<CefBrowser> browser,
    const CefKeyEvent &event, CefEventHandle os_event, bool *is_keyboard_shortcut)
{
    return false;
}

bool InternalCefClient::OnKeyEvent(CefRefPtr<CefBrowser> browser,
    const CefKeyEvent &event, CefEventHandle os_event)
{
    return false;
}

CefRefPtr<CefLoadHandler> InternalCefClient::GetLoadHandler()
{
    return CefRefPtr<CefLoadHandler>();
}

void InternalCefClient::OnLoadingStateChange(CefRefPtr<CefBrowser> browser,
    bool isLoading, bool canGoBack, bool canGoForward)
{
}

void InternalCefClient::OnLoadStart(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, TransitionType transition_type)
{
}

void InternalCefClient::OnLoadEnd(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, int httpStatusCode)
{
    if (CefWebEnginePage *page = mwebEngine->mbrowserPageMap.value(browser))
        emit page->loadFinished(true);
}

void InternalCefClient::OnLoadError(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, ErrorCode errorCode, const CefString &errorText, const CefString &failedUrl)
{
}

CefRefPtr<CefRenderHandler> InternalCefClient::GetRenderHandler()
{
    return CefRefPtr<CefRenderHandler>();
}

CefRefPtr<CefAccessibilityHandler> InternalCefClient::GetAccessibilityHandler()
{
    return CefRefPtr<CefAccessibilityHandler>();
}

bool InternalCefClient::GetRootScreenRect(CefRefPtr<CefBrowser> browser, CefRect &rect)
{
    return false;
}

void InternalCefClient::GetViewRect(CefRefPtr<CefBrowser> browser, CefRect &rect)
{
}

bool InternalCefClient::GetScreenPoint(CefRefPtr<CefBrowser> browser, int viewX, int viewY, int &screenX, int &screenY)
{
    return false;
}

bool InternalCefClient::GetScreenInfo(CefRefPtr<CefBrowser> browser, CefScreenInfo &screen_info)
{
    return false;
}

void InternalCefClient::OnPopupShow(CefRefPtr<CefBrowser> browser, bool show)
{
}

void InternalCefClient::OnPopupSize(CefRefPtr<CefBrowser> browser, const CefRect &rect)
{
}

void InternalCefClient::OnPaint(CefRefPtr<CefBrowser> browser,
    PaintElementType type, const RectList &dirtyRects, const void *buffer, int width, int height)
{
}

void InternalCefClient::OnAcceleratedPaint(CefRefPtr<CefBrowser> browser,
    PaintElementType type, const RectList &dirtyRects, void *shared_handle)
{
}

bool InternalCefClient::StartDragging(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefDragData> drag_data, CefRenderHandler::DragOperationsMask allowed_ops, int x, int y)
{
    return false;
}

void InternalCefClient::UpdateDragCursor(CefRefPtr<CefBrowser> browser, DragOperation operation)
{
}

void InternalCefClient::OnScrollOffsetChanged(CefRefPtr<CefBrowser> browser, double x, double y)
{
}

void InternalCefClient::OnImeCompositionRangeChanged(CefRefPtr<CefBrowser> browser, const CefRange &selected_range, const RectList &character_bounds)
{
}

void InternalCefClient::OnTextSelectionChanged(CefRefPtr<CefBrowser> browser, const CefString &selected_text, const CefRange &selected_range)
{
}

void InternalCefClient::OnVirtualKeyboardRequested(CefRefPtr<CefBrowser> browser, TextInputMode input_mode)
{
}

CefRefPtr<CefRequestHandler> InternalCefClient::GetRequestHandler()
{
    return this;
}

bool InternalCefClient::OnBeforeBrowse(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, CefRefPtr<CefRequest> request, bool user_gesture, bool is_redirect)
{
    CEF_REQUIRE_UI_THREAD();

    mmessageRouter->OnBeforeBrowse(browser, frame);
    return false;
}

bool InternalCefClient::OnOpenURLFromTab(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, const CefString &target_url, CefRequestHandler::WindowOpenDisposition target_disposition, bool user_gesture)
{
    CEF_REQUIRE_UI_THREAD();
    return false;
}

void InternalCefClient::OnRenderProcessTerminated(CefRefPtr<CefBrowser> browser, TerminationStatus status)
{
    CEF_REQUIRE_UI_THREAD();
    mmessageRouter->OnRenderProcessTerminated(browser);
    if (browser)
    {
        CefString url = browser->GetMainFrame()->GetURL();
        if (!url.empty())
            browser->GetMainFrame()->LoadURL(url);
    }
}

CefRefPtr<CefResourceRequestHandler> InternalCefClient::GetResourceRequestHandler(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, CefRefPtr<CefRequest> request, bool is_navigation, bool is_download,
    const CefString &request_initiator, bool &disable_default_handling)
{
    return this;
}

CefResourceRequestHandler::ReturnValue InternalCefClient::OnBeforeResourceLoad(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, CefRefPtr<CefRequest> request, CefRefPtr<CefCallback> callback)
{
    auto url = request->GetURL().ToString();
    return mresourceManager->OnBeforeResourceLoad(browser, frame, request, callback);
}

CefRefPtr<CefResourceHandler> InternalCefClient::GetResourceHandler(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, CefRefPtr<CefRequest> request)
{
    return mresourceManager->GetResourceHandler(browser, frame, request);
}

void InternalCefClient::OnProtocolExecution(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, CefRefPtr<CefRequest> request, bool &allow_os_execution)
{
}

CefRefPtr<CefDownloadHandler> InternalCefClient::GetDownloadHandler()
{
    return this;
}

void InternalCefClient::OnBeforeDownload(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefDownloadItem> download_item, const CefString &suggested_name, CefRefPtr<CefBeforeDownloadCallback> callback)
{
}

void InternalCefClient::OnDownloadUpdated(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefDownloadItem> download_item, CefRefPtr<CefDownloadItemCallback> callback)
{
}

CefWebEnginePage *InternalCefClient::findPage(quintptr windowId) const
{
    for (CefWebEnginePage *page : mwebEngine->mpages)
    {
        quintptr id = page->property("windowId").value<quintptr>();
        if (id == windowId)
            return page;
    }
    return nullptr;
}
