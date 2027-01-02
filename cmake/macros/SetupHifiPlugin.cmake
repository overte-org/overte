#
#  Created by Bradley Austin Davis on 2015/10/25
#  Copyright 2015 High Fidelity, Inc.
#
#  Distributed under the Apache License, Version 2.0.
#  See the accompanying file LICENSE or http:#www.apache.org/licenses/LICENSE-2.0.html
#
macro(SETUP_HIFI_PLUGIN)
    setup_hifi_library(${ARGV})
    target_compile_definitions(${TARGET_NAME} PRIVATE QT_STATICPLUGIN)
    set_property(GLOBAL APPEND PROPERTY OVERTE_STATIC_CLIENT_PLUGIN_TARGETS "${TARGET_NAME}")
    set_property(GLOBAL APPEND PROPERTY OVERTE_STATIC_CLIENT_PLUGIN_PROVIDERS "${${TARGET_NAME}_PLUGIN_PROVIDER}")
endmacro()
