//
//  Created by Bradley Austin Davis on 2015/12/03
//  Derived from interface/src/GLCanvas.h created by Stephen Birarda on 8/14/13.
//  Copyright 2013-2015 High Fidelity, Inc.
//
//  Distributed under the Apache License, Version 2.0.
//  See the accompanying file LICENSE or http://www.apache.org/licenses/LICENSE-2.0.html
//

#ifndef hifi_GLWidget_h
#define hifi_GLWidget_h

#include "GraphicsWidget.h"

class QOpenGLContext;

/// customized canvas that simply forwards requests/events to the singleton application
class GLWidget : public GraphicsWidget {
    Q_OBJECT

public:
    GLWidget();
    ~GLWidget() override;
    void createContext(QOpenGLContext* shareContext = nullptr) override;
    bool makeCurrent() override;
    void doneCurrent() override;
    void swapBuffers() override;
    QOpenGLContext* qglContext() override;
};

#endif // hifi_GLCanvas_h
