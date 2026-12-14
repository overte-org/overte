
# Declare dependencies
macro (setup_testcase_dependencies)
  setup_memory_debugger()
  setup_thread_debugger()


  # link in the shared libraries
  link_hifi_libraries(shared test-utils)

  package_libraries_for_deployment()


  if("${TARGET_NAME}" STREQUAL "shared-PathUtilsTests")

    # Generate a Qt resource file for testing. Contents aren't important currently, it just needs to exist.
    set(RESOURCES_QRC "${CMAKE_CURRENT_BINARY_DIR}/resources.qrc") # QRC is the source file -- list of resources
    set(RESOURCES_RCC "${CMAKE_CURRENT_BINARY_DIR}/resources.rcc") # RCC is the compiled file -- final resource data

    message(STATUS "Generating Qt resource file for testing ${CMAKE_CURRENT_SOURCE_DIR}/resources into   ${RESOURCES_QRC} ")
    generate_qrc(OUTPUT ${RESOURCES_QRC} PATH ${CMAKE_CURRENT_SOURCE_DIR}/resources GLOBS *)
    qt5_add_binary_resources(test_resources "${RESOURCES_QRC}" DESTINATION "${RESOURCES_RCC}")

    add_dependencies(${TARGET_NAME} test_resources)

    # Create a fake plugin directory. The test has no plugins, but it allows testing plugin path.
    add_custom_command(TARGET shared-PathUtilsTests POST_BUILD COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/plugins )

    # Create a fake FHS structure. The FHS auto-detection detects the layout based on the location of the binary, so to test
    # that we just need to make this structure and copy the test into it.
    add_custom_command(TARGET shared-PathUtilsTests POST_BUILD COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/fhs/usr/bin )
    add_custom_command(TARGET shared-PathUtilsTests POST_BUILD COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/fhs/etc/overte )
    add_custom_command(TARGET shared-PathUtilsTests POST_BUILD COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/fhs/var/run/overte )
    add_custom_command(TARGET shared-PathUtilsTests POST_BUILD COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/fhs/usr/lib/overte )
    add_custom_command(TARGET shared-PathUtilsTests POST_BUILD COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/fhs/usr/lib/overte/plugins )
    add_custom_command(TARGET shared-PathUtilsTests POST_BUILD COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/fhs/usr/share/overte )
    add_custom_command(TARGET shared-PathUtilsTests POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_BINARY_DIR}/shared-PathUtilsTests ${CMAKE_CURRENT_BINARY_DIR}/fhs/usr/bin/ )

  endif()
endmacro ()

setup_hifi_testcase()
