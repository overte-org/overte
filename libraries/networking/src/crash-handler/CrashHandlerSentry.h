//
//  CrashHandlerSentry.cpp
//  libraries/networking/src/crash-handler
//
//  Copyright 2026 Overte e.V.
//
//  Distributed under the Apache License, Version 2.0.
//  See the accompanying file LICENSE or http://www.apache.org/licenses/LICENSE-2.0.html
//

#if HAS_SENTRY

#ifndef overte_CrashHandlerSentry_h
#define overte_CrashHandlerSentry_h

#include "CrashHandler.h"
#include <QMutex>

class CrashHandlerSentry : public CrashHandler {
    Q_OBJECT

    public:


    virtual void setTag(std::string name, std::string value) override;

    virtual void setContext(const QString &sectionName, const QString &key, const QVariant &value) override;

    virtual void attachFile(const QString &file) override;

    virtual void clearAttachments() override;


    virtual void setCounter(const QString &name, qint64 value) override;

    virtual void setGauge(const QString &name, double value, MetricsUnit unit = MetricsUnit::None) override;


    protected:

    virtual bool startCrashHandler() override;

    virtual void setCrashReportingEnabled([[maybe_unused]] bool value) override;

    virtual void sendLogMessage(QtMsgType type, const QMessageLogContext &context, const QString &msg) override;

    private:
        QMutex _contextMutex;
        QVariantMap _context;
};


#endif

#endif
