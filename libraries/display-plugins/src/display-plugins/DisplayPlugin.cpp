//
//  Created by Bradley Austin Davis on 2015/05/29
//  Copyright 2015 High Fidelity, Inc.
//
//  Distributed under the Apache License, Version 2.0.
//  See the accompanying file LICENSE or http://www.apache.org/licenses/LICENSE-2.0.html
//
#include "DisplayPlugin.h"

#include <vector>

#include <plugins/PluginManager.h>

#include <shared/GlobalAppProperties.h>

#include "NullDisplayPlugin.h"
#include "stereo/SideBySideStereoDisplayPlugin.h"
#include "stereo/InterleavedStereoDisplayPlugin.h"
#include "hmd/DebugHmdDisplayPlugin.h"
#include "Basic2DWindowOpenGLDisplayPlugin.h"
#include "VulkanDisplayPlugin.h"

const QString& DisplayPlugin::MENU_PATH() {
    static const QString value = "Display";
    return value;
}

#if !defined(CUSTOM_DISPLAY_PLUGINS)
// TODO migrate to a DLL model where plugins are discovered and loaded at runtime by the PluginManager class
DisplayPluginList getDisplayPlugins() {
    std::vector<DisplayPlugin*> pluginPool;
    pluginPool.push_back(new Basic2DWindowOpenGLDisplayPlugin());
    pluginPool.push_back(new VulkanDisplayPlugin());
    pluginPool.push_back(new DebugHmdDisplayPlugin());
#ifdef DEBUG
    pluginPool.push_back(new NullDisplayPlugin());
#endif

#if !defined(Q_OS_ANDROID)
    // VKTODO: Add stereo support for Vulkan.
    if (hifi::properties::getGraphicsAPI() != hifi::properties::GraphicsAPI::Vulkan) {
        // SBS left/right
        pluginPool.push_back(new SideBySideStereoDisplayPlugin());
        // Interleaved left/right
        pluginPool.push_back(new InterleavedStereoDisplayPlugin());
    }
#endif

    DisplayPluginList result;
    for (DisplayPlugin* plugin : pluginPool) {
        if (plugin->isSupported()) {
            plugin->init();
            result.push_back(DisplayPluginPointer(plugin));
        } else {
            delete plugin;
        }
    }
    return result;
}
#endif