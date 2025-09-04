#include <QTabWidget>
#include <QTimer>
#include <QTabBar>

#include "CefWebEngineCore/CefWebEngine.h"
#include "CefWebEngineWidgets/CefWebEngineView.h"

#include "WebView.h"

WebView::WebView(QWidget *parent)
    : QMainWindow(parent),
    mtabWidget(new QTabWidget(this))
{
    setCentralWidget(mtabWidget);
    mtabWidget->setTabsClosable(true);
    mtabWidget->setMovable(true);
    mtabWidget->setDocumentMode(true);
    mtabWidget->setElideMode(Qt::ElideRight);
    connect(mtabWidget, &QTabWidget::tabCloseRequested, this, [=](int index) {
        QWidget *widget = mtabWidget->widget(index);
        mtabWidget->removeTab(index);
        // qt bug 将 parent 设为 nullptr，否则删除时导致整个窗口关闭。
        widget->setParent(nullptr);
        if (widget)
            delete widget;
    });

    auto view = new CefWebEngineView;
    connect(view, &CefWebEngineView::newWindowRequested, this, &WebView::setupSubView);
    view->load(QUrl("https://www.baidu.com"));
    addPage(view);
}

WebView::~WebView()
{
}

void WebView::addPage(CefWebEngineView *view)
{
    int index = mtabWidget->addTab(view, view->windowIcon(), view->windowTitle());
    mtabWidget->setCurrentIndex(index);
    mtabWidget->setTabToolTip(index, view->windowTitle());
    connect(view, &CefWebEngineView::windowTitleChanged, this, [=](const QString &title) {
        int index = mtabWidget->indexOf(view);
        mtabWidget->setTabText(index, title);
        mtabWidget->setTabToolTip(index, title);
    });
    connect(view, &CefWebEngineView::windowIconChanged, this, [=](const QIcon &icon) {
        int index = mtabWidget->indexOf(view);
        mtabWidget->setTabIcon(index, icon);
    });

    auto action = new QAction(view);
    action->setShortcut(QKeySequence("Ctrl+`"));
    action->setShortcutContext(Qt::WindowShortcut);
    view->addAction(action);
    connect(action, &QAction::triggered, this, [=]() {
        view->page()->showDevTools();
    });
}

void WebView::setupSubView(const QUrl &url, CefWebEnginePage **page)
{
    auto view = new CefWebEngineView;
    connect(view, &CefWebEngineView::newWindowRequested, this, &WebView::setupSubView);
    view->setPage(CefWebEngine::instance()->createPage(url, view->winId(), false));
    *page = view->page();
    QTimer::singleShot(0, this, [=]() { addPage(view); });
}
