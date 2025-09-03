#include <QTabWidget>
#include <QTimer>

#include "CefWebEngineCore/CefWebEngine.h"
#include "CefWebEngineWidgets/CefWebEngineView.h"

#include "WebView.h"

WebView::WebView(QWidget *parent)
    : QMainWindow(parent),
    mtabWidget(new QTabWidget(this))
{
    setCentralWidget(mtabWidget);
    mtabWidget->setTabsClosable(true);
    connect(mtabWidget, &QTabWidget::tabCloseRequested, this, [=](int index) {
        QWidget *widget = mtabWidget->widget(index);
        mtabWidget->removeTab(index);
        if (widget)
            widget->deleteLater();
    });

    auto view = new CefWebEngineView;
    connect(view, &CefWebEngineView::newWindowRequested, this, &WebView::setupSubView);
    view->load(QUrl("https://www.baidu.com"));
    addPage(view);
}

WebView::~WebView()
{
}

void WebView::setupSubView(const QUrl &url, CefWebEnginePage **page)
{
    auto view = new CefWebEngineView;
    connect(view, &CefWebEngineView::newWindowRequested, this, &WebView::setupSubView);
    view->setPage(CefWebEngine::instance()->createPage(url, view->winId(), false));
    *page = view->page();
    QTimer::singleShot(0, this, [=]() { addPage(view); });
}

void WebView::addPage(CefWebEngineView *view)
{
    int index = mtabWidget->addTab(view, view->windowTitle());
    mtabWidget->setCurrentIndex(index);
}
