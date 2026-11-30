//
//
//  Created by Bradley Austin Davis on 2015/12/03
//  Derived from interface/src/GLCanvas.cpp created by Stephen Birarda on 8/14/13.
//  Copyright 2013-2015 High Fidelity, Inc.
//
//  Distributed under the Apache License, Version 2.0.
//  See the accompanying file LICENSE or http://www.apache.org/licenses/LICENSE-2.0.html
//

#include "GLWidget.h"

#include "Config.h"

#include <mutex>

#include <QtGlobal>

#include <QtGui/QPaintEngine>
#include <QtGui/QWindow>

#include "Context.h"
#include "GLHelpers.h"

class GLPaintEngine : public QPaintEngine {
    bool begin(QPaintDevice *pdev) override { return true; }
    bool end() override { return true; }
    void updateState(const QPaintEngineState &state) override { }
    void drawPixmap(const QRectF &r, const QPixmap &pm, const QRectF &sr) override { }
    Type type() const override { return OpenGL2; }
};

GLWidget::GLWidget() : GraphicsWidget() {
    _paintEngine = new GLPaintEngine();
}

GLWidget::~GLWidget() {
}

void GLWidget::createContext(QOpenGLContext* shareContext) {
    _context = new gl::Context();
    _context->setWindow(windowHandle());
    _context->create(shareContext);
    _context->makeCurrent();
    _context->clear();
    _context->doneCurrent();
}

void GLWidget::swapBuffers() {
    _context->swapBuffers();
}

bool GLWidget::makeCurrent() {
    gl::Context::makeCurrent(_context->qglContext(), windowHandle());
    return _context->makeCurrent();
}

QOpenGLContext* GLWidget::qglContext() {
    return _context->qglContext();
}

void GLWidget::doneCurrent() {
    _context->doneCurrent();
}
