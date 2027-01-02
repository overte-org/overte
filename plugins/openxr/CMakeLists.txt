#
# Copyright 2024 Lubosz Sarnecki
# Copyright 2024 Overte e.V.
#
# SPDX-License-Identifier: Apache-2.0
#

set(TARGET_NAME openxr)
set(${TARGET_NAME}_PLUGIN_PROVIDER OpenXrProvider)
setup_hifi_plugin(Gui Qml Multimedia)
link_hifi_libraries(shared task gl qml networking controllers ui
    plugins display-plugins ui-plugins input-plugins
    audio-client render-utils graphics shaders gpu render
    material-networking model-networking model-baker hfm
    model-serializers ktx image procedural ${PLATFORM_GL_BACKEND})
include_hifi_library_headers(octree)
include_hifi_library_headers(script-engine)

target_x11()
target_openxr()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    # Silence GCC warnings
    target_compile_options(openxr PRIVATE -Wno-missing-field-initializers)
endif()
