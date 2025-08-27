#pragma once

#include <QObject>
#include <QUrl>

#include "CefWebEngineCore/CefWebEngineCoreGlobal.h"

class CEFWEBENGINECORE_EXPORT CefWebEngine : public QObject
{
    Q_OBJECT

public:
    CefWebEngine(int argc, char *argv [], QObject *parent = nullptr);
    ~CefWebEngine();

    static CefWebEngine *instance() { return self; }

private:
    Q_DISABLE_COPY(CefWebEngine);
    static CefWebEngine *self;
};