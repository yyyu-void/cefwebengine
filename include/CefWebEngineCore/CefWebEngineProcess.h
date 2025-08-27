#pragma once

#include <QObject>

#include "CefWebEngineCore/CefWebEngineCoreGlobal.h"

class CEFWEBENGINECORE_EXPORT CefWebEngineProcess : public QObject
{
    Q_OBJECT

public:
    CefWebEngineProcess(QObject *parent = nullptr);
    ~CefWebEngineProcess();

    static int run(int argc, char *argv[]);
};