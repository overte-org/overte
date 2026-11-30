//
//  Created by Bradley Austin Davis on 2015/12/03
//  Copyright 2013-2018 High Fidelity, Inc.
//  Copyright 2020 Maki.
//  Copyright 2023-2025 Overte e.V.
//
//  Distributed under the Apache License, Version 2.0.
//  See the accompanying file LICENSE or http://www.apache.org/licenses/LICENSE-2.0.html
//


#pragma once

#include <gl/GraphicsWidget.h>
#include "Context.h"
#include "VulkanSwapChain.h"

namespace vks {
struct Context;
}

class QOpenGLContext;

/// customized canvas that simply forwards requests/events to the singleton application
class VKWidget : public GraphicsWidget {
    Q_OBJECT

    friend struct vks::Context;

public:
    VKWidget(QWidget* parent = nullptr);
    ~VKWidget() override;

    void createContext(QOpenGLContext* shareContext = nullptr) override;
    bool makeCurrent() override;
    void doneCurrent() override;
    void swapBuffers() override;
    QOpenGLContext* qglContext() override;

public:
    VKWindow* _mainWindow; // For getting Vulkan surface, VKTODO: make a better way of setting it
};