#
#  LinkSentry.cmake
#  cmake/macros
#
#  Copyright 2026 Overte e.V.
#
#  Distributed under the Apache License, Version 2.0.
#  See the accompanying file LICENSE or http:#www.apache.org/licenses/LICENSE-2.0.html
#

macro(link_sentry)
  if (OVERTE_USE_SENTRY)
    if (OVERTE_BACKTRACE_URL STREQUAL "")
        message(FATAL_ERROR "Sentry is enabled, but -DOVERTE_BACKTRACE_URL is empty!")
    endif()
    if (OVERTE_BACKTRACE_TOKEN STREQUAL "")
        message(FATAL_ERROR "Sentry is enabled, but -DOVERTE_BACKTRACE_TOKEN is empty!")
    endif()

    find_package(Sentry QUIET REQUIRED)

    add_definitions(-DHAS_SENTRY)
    add_definitions(-DOVERTE_BACKTRACE_URL=\"${OVERTE_BACKTRACE_URL}\")
    add_definitions(-DOVERTE_BACKTRACE_TOKEN=\"${OVERTE_BACKTRACE_TOKEN}\")

    target_link_libraries(${TARGET_NAME} sentry-native::sentry-native)
  endif()
endmacro()
