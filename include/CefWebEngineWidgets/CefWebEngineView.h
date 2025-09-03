#pragma once

#include <QWidget>

#include "CefWebEngineCore/CefWebEnginePage.h"
#include "CefWebEngineWidgets/CefWebEngineWidgetsGlobal.h"

class CEFWEBENGINEWIDGETS_EXPORT CefWebEngineView : public QWidget
{
    Q_OBJECT

public:
    CefWebEngineView(QWidget *parent = nullptr);
    ~CefWebEngineView();

    void setPage(CefWebEnginePage *);
    CefWebEnginePage *page() const { return mpage; }

    void load(const QUrl &url);

signals:
    void newWindowRequested(const QUrl &url, CefWebEnginePage **page);

protected:
    void resizeEvent(QResizeEvent *ev) override;

private:
    CefWebEnginePage *mpage;
};