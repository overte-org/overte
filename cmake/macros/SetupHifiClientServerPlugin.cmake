#
#  Created by Brad Hefta-Gaub on 2016/07/07
#  Copyright 2016 High Fidelity, Inc.
#  Copyright 2025-2026 Overte e.V.
#
#  Distributed under the Apache License, Version 2.0.
#  See the accompanying file LICENSE or http:#www.apache.org/licenses/LICENSE-2.0.html
#
macro(SETUP_HIFI_CLIENT_SERVER_PLUGIN)
  setup_hifi_library()
  target_compile_definitions(${TARGET_NAME} PRIVATE QT_STATICPLUGIN)
  set_property(GLOBAL APPEND PROPERTY OVERTE_STATIC_CLIENT_SERVER_PLUGIN_TARGETS "${TARGET_NAME}")
  set_property(GLOBAL APPEND PROPERTY OVERTE_STATIC_CLIENT_SERVER_PLUGIN_PROVIDERS "${${TARGET_NAME}_PLUGIN_PROVIDER}")
endmacro()
