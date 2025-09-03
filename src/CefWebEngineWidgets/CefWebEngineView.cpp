#include <QResizeEvent>

#include "CefWebEngineCore/CefWebEngine.h"
#include "CefWebEngineWidgets/CefWebEngineView.h"

CefWebEngineView::CefWebEngineView(QWidget *parent)
    : QWidget(parent),
    mpage(nullptr)
{
    setAttribute(Qt::WA_NativeWindow);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
}

CefWebEngineView::~CefWebEngineView()
{
}

void CefWebEngineView::setPage(CefWebEnginePage *page)
{
    if (mpage)
        delete mpage;

    mpage = page;
    if (page)
    {
        if(!page->parent())
            page->setParent(this);
        
        setWindowTitle(page->title());
        connect(page, &CefWebEnginePage::titleChanged, this, &CefWebEngineView::setWindowTitle);
        connect(page, &CefWebEnginePage::newWindowRequested, this, &CefWebEngineView::newWindowRequested, Qt::BlockingQueuedConnection);
        page->resize(size() * devicePixelRatioF());
    }
}

void CefWebEngineView::load(const QUrl &url)
{
    if (mpage)
        mpage->load(url);
    else
        setPage(CefWebEngine::instance()->createPage(url, winId()));
}

void CefWebEngineView::resizeEvent(QResizeEvent *ev)
{
    QWidget::resizeEvent(ev);
    if (mpage)
        mpage->resize(ev->size() * devicePixelRatioF());
}