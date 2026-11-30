# 
#  Created by Bradley Austin Davis on 2016/02/16
#
#  Distributed under the Apache License, Version 2.0.
#  See the accompanying file LICENSE or http://www.apache.org/licenses/LICENSE-2.0.html
# 
macro(TARGET_VULKAN)
    find_package(Vulkan QUIET REQUIRED)
    find_package(VulkanMemoryAllocator QUIET REQUIRED)
    if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
        find_package(Qt5 COMPONENTS X11Extras QUIET REQUIRED)
    endif()
    target_include_directories(${TARGET_NAME} PRIVATE ${VULKAN_INCLUDE_DIR})
    target_link_libraries(${TARGET_NAME} GPUOpen::VulkanMemoryAllocator)
    target_link_libraries(${TARGET_NAME} ${VULKAN_LIBRARY})
    if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
        target_link_libraries(${TARGET_NAME} ${Qt5X11Extras_LIBRARIES})
    endif()
endmacro()
