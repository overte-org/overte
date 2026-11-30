//
//  Created by Overte contributors on 2026/11/28
//  Copyright 2013-2015 High Fidelity, Inc.
//  Copyright 2026 Overte e.V.
//
//  Distributed under the Apache License, Version 2.0.
//  See the accompanying file LICENSE or http://www.apache.org/licenses/LICENSE-2.0.html
//

#ifndef hifi_GraphicsWidget_h
#define hifi_GraphicsWidget_h

#include <QtWidgets/QWidget>

namespace gl {
    class Context;
}

class QOpenGLContext;
class QPaintEngine;

class GraphicsWidget : public QWidget {
    Q_OBJECT

public:
    explicit GraphicsWidget(QWidget* parent = nullptr);
    ~GraphicsWidget() override;

    int getDeviceWidth() const;
    int getDeviceHeight() const;
    QSize getDeviceSize() const { return QSize(getDeviceWidth(), getDeviceHeight()); }
    QPaintEngine* paintEngine() const override;

    virtual void createContext(QOpenGLContext* shareContext = nullptr) = 0;
    virtual bool makeCurrent() = 0;
    virtual void doneCurrent() = 0;
    virtual void swapBuffers() = 0;
    virtual QOpenGLContext* qglContext() = 0;

    gl::Context* context() { return _context; }

    virtual QVariant inputMethodQuery(Qt::InputMethodQuery query) const override;

protected:
    virtual bool nativeEvent(const QByteArray& eventType, void* message, long* result) override;
    virtual bool event(QEvent* event) override;

    gl::Context* _context { nullptr };
    QPaintEngine* _paintEngine { nullptr };

private:
    bool _vsyncSupported { false };
};

#endif // hifi_GraphicsWidget_h
