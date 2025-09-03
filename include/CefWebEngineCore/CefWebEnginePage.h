#pragma once

#include <QObject>
#include <QUrl>

#include "CefWebEngineCore/CefWebEngineCoreGlobal.h"

class CefWebEnginePagePrivate;

class CEFWEBENGINECORE_EXPORT CefWebEnginePage : public QObject
{
    Q_OBJECT

public:
    CefWebEnginePage(QObject *parent = nullptr);
    ~CefWebEnginePage();

    void load(const QUrl &url);
    void reload();
    QUrl url() const;

    void resize(const QSize &size);
    QSize size() const;

    void setTitle(const QString &title);
    QString title() const;

    void showDevTools();

signals:
    void loadStarted();
    void loadProgressChanged(int progress);
    void loadFinished(bool ok);
    void errorOccurred(const QString &error);

    void titleChanged(const QString &title);
    void urlChanged(const QUrl &url);
    void faviconUrlChanged(const QList<QUrl> &urls);

    void renderProcessTerminated();
    void fullScreenRequested(bool fullScreen);
    void newWindowRequested(const QUrl &url, CefWebEnginePage **page);

private:
    void setBrowser(void *browser);
    bool hasBrowser() const;

private:
    Q_DECLARE_PRIVATE(CefWebEnginePage);
    QScopedPointer<CefWebEnginePagePrivate> d_ptr;

    friend class InternalCefClient;
};