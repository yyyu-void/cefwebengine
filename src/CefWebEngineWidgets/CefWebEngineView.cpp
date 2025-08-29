#include <QResizeEvent>

#include "CefWebEngineWidgets/CefWebEngineView.h"

CefWebEngineView::CefWebEngineView(QWidget *parent)
    : QWidget(parent),
    mpage(nullptr)
{
    setAttribute(Qt::WA_NativeWindow);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setPage(new CefWebEnginePage(winId(), this));
}

CefWebEngineView::~CefWebEngineView()
{
}

void CefWebEngineView::setPage(CefWebEnginePage *page)
{
    if (mpage)
        delete mpage;

    mpage = page;
    if (mpage)
    {
        connect(mpage, &CefWebEnginePage::titleChanged, this, &CefWebEngineView::setWindowTitle);
        mpage->resize(size() * devicePixelRatioF());
    }
}

void CefWebEngineView::load(const QUrl &url)
{
    if (mpage)
        mpage->load(url);
}

void CefWebEngineView::resizeEvent(QResizeEvent *ev)
{
    QWidget::resizeEvent(ev);
    if (mpage)
        mpage->resize(ev->size() * devicePixelRatioF());
}