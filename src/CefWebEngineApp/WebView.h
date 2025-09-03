#pragma once

#include <QMainWindow>
#include <QUrl>

class CefWebEngineView;
class CefWebEnginePage;
class QTabWidget;
    
class WebView : public QMainWindow
{
    Q_OBJECT
        
public:
    WebView(QWidget *parent = nullptr);
    ~WebView();

public slots:
    void addPage(CefWebEngineView *view);

private slots:
    void setupSubView(const QUrl &url, CefWebEnginePage **page);

private:
    QTabWidget *mtabWidget;
};
