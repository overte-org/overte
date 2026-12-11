#
#  EnableLinkTimeOptimization.cmake
#  cmake/macros
#
#  Copyright 2026 Overte e.V.
#
#  Distributed under the Apache License, Version 2.0.
#  See the accompanying file LICENSE or http://www.apache.org/licenses/LICENSE-2.0.html
#

macro(EnableLinkTimeOptimization)
    if(OVERTE_ENABLE_LTO AND NOT ${TARGET_NAME}_DISABLE_LTO)
        if(NOT DEFINED OVERTE_IPO_SUPPORTED)
            include(CheckIPOSupported)
            check_ipo_supported(RESULT _overte_ipo_result OUTPUT _overte_ipo_output)
            set(OVERTE_IPO_SUPPORTED ${_overte_ipo_result})
            if(NOT _overte_ipo_result)
                message(WARNING "LTO is not supported: ${_overte_ipo_output}")
            endif()
        endif()
        if(OVERTE_IPO_SUPPORTED)
            set_property(TARGET ${TARGET_NAME} PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
        endif()
    endif()
endmacro()
