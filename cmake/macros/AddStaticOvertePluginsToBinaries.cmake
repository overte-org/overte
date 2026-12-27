#
#  AddStaticOvertePluginsToBinaries.cmake
#  cmake/macros
#
#  Copyright 2026 Overte e.V.
#
#  Distributed under the Apache License, Version 2.0.
#  See the accompanying file LICENSE or http:#www.apache.org/licenses/LICENSE-2.0.html
#

macro(AddStaticOvertePluginsToBinaries)
  get_property(plugin_client_targets GLOBAL PROPERTY OVERTE_STATIC_CLIENT_PLUGIN_TARGETS)
  get_property(plugin_client_providers GLOBAL PROPERTY OVERTE_STATIC_CLIENT_PLUGIN_PROVIDERS)

  get_property(plugin_server_targets GLOBAL PROPERTY OVERTE_STATIC_CLIENT_SERVER_PLUGIN_TARGETS)
  get_property(plugin_server_providers GLOBAL PROPERTY OVERTE_STATIC_CLIENT_SERVER_PLUGIN_PROVIDERS)

  list(APPEND plugin_client_targets ${plugin_server_targets})
  list(APPEND plugin_client_providers ${plugin_server_providers})

  if(OVERTE_BUILD_CLIENT)
    if (APPLE)
      set(bin_name Overte)
    else()
      set(bin_name interface)
    endif()

    set(import_cpp "${CMAKE_CURRENT_BINARY_DIR}/generated_plugin_imports_for_interface.cpp")
    file(WRITE "${import_cpp}" "#include <QtPlugin>\n")
    foreach(plugin_provider IN LISTS plugin_client_providers)
      file(APPEND "${import_cpp}" "Q_IMPORT_PLUGIN(${plugin_provider})\n")
    endforeach()

    target_sources("${bin_name}" PRIVATE ${import_cpp})
    target_link_libraries("${bin_name}" ${plugin_client_targets})
  endif()

  if (OVERTE_BUILD_SERVER)
    set(bin_name assignment-client)

    set(import_cpp "${CMAKE_CURRENT_BINARY_DIR}/generated_plugin_imports_for_assignment-client.cpp")
    file(WRITE "${import_cpp}" "#include <QtPlugin>\n")
    foreach(plugin_provider IN LISTS plugin_server_providers)
      file(APPEND "${import_cpp}" "Q_IMPORT_PLUGIN(${plugin_provider})\n")
    endforeach()

    target_sources("${bin_name}" PRIVATE ${import_cpp})
    target_link_libraries("${bin_name}" ${plugin_server_targets})
  endif()
endmacro()

