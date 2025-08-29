#pragma once

#include <QObject>
#include <QUrl>

#include "CefWebEngineCore/CefWebEngineCoreGlobal.h"

class CefWebEnginePagePrivate;

class CEFWEBENGINECORE_EXPORT CefWebEnginePage : public QObject
{
    Q_OBJECT

public:
    CefWebEnginePage(quintptr windowId, QObject *parent = nullptr);
    ~CefWebEnginePage();

    void load(const QUrl &url);
    QUrl url() const;

    void resize(const QSize &size);

signals:
    void loadStarted();
    void loadProgressChanged(int progress);
    void loadFinished(bool ok);
    void titleChanged(const QString &title);
    void urlChanged(const QUrl &url);
    void iconChanged(const QIcon &icon);
    void renderProcessTerminated();
    void fullScreenRequested(bool fullScreen);
    void certificateError(const QString &error);

private:
    Q_DECLARE_PRIVATE(CefWebEnginePage);
    QScopedPointer<CefWebEnginePagePrivate> d_ptr;
};