//
//  Created by Bradley Austin Davis on 2015/12/03
//  Copyright 2013-2018 High Fidelity, Inc.
//  Copyright 2020 Maki.
//  Copyright 2024 Overte e.V.
//
//  Distributed under the Apache License, Version 2.0.
//  See the accompanying file LICENSE or http://www.apache.org/licenses/LICENSE-2.0.html
//

#include "VKWidget.h"

#include "Config.h"

#include <mutex>

#include <QtGlobal>
#include <QGuiApplication>
#include <qpa/qplatformnativeinterface.h>

#include <QtGui/QPaintEngine>
#include <QtGui/QWindow>

#include "Context.h"
#include "gl/Context.h"

class NullPaintEngine : public QPaintEngine {
    bool begin(QPaintDevice *pdev) override { return true; }
    bool end() override { return true; }
    void updateState(const QPaintEngineState &state) override { }
    void drawPixmap(const QRectF &r, const QPixmap &pm, const QRectF &sr) override { }
    Type type() const override { return User; }
};


VKWidget::VKWidget(QWidget* parent) : GraphicsWidget(parent) {
    _paintEngine = new NullPaintEngine(); // VKTODO: what is it used for?
    //vks::Context::get().registerWidget(this);
    //_device = _vksContext.device->logicalDevice;
}

VKWidget::~VKWidget() {
}

void VKWidget::createContext(QOpenGLContext* shareContext) {
    _context = new gl::OffscreenContext();
    _context->create(shareContext);
    _context->makeCurrent();
    _context->clear();
    _context->doneCurrent();
}

void VKWidget::swapBuffers() {
    _context->swapBuffers();
}

bool VKWidget::makeCurrent() {
    gl::Context::makeCurrent(_context->qglContext(), _context->getWindow()); // VKTODO
    return _context->makeCurrent();
}

QOpenGLContext* VKWidget::qglContext() {
    return _context->qglContext();
}

void VKWidget::doneCurrent() {
    _context->doneCurrent();
}
