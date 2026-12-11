# Generated from DD99XX (0.10.0) by tools/export_public; do not edit here: changes are made in DD99XX.
cmake_minimum_required(VERSION 3.24)
project(
    dd99xx_assertion
    VERSION 0.5.0
    HOMEPAGE_URL "https://github.com/Delta-dev-99/dd99xx_assertion"
    LANGUAGES CXX
)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

option(DD99XX_ASSERTION_TESTS "Build and register the tests of dd99xx_assertion" ${PROJECT_IS_TOP_LEVEL})
option(DD99XX_ASSERTION_INSTALL "Generate the install rules of dd99xx_assertion" ON)

add_library(dd99xx_assertion INTERFACE)
add_library(dd99xx::assertion ALIAS dd99xx_assertion)
add_library(dd99xx::assertion::hosted ALIAS dd99xx_assertion) # the name of the same target inside DD99XX
set_target_properties(dd99xx_assertion PROPERTIES EXPORT_NAME assertion)
target_include_directories(
    dd99xx_assertion INTERFACE "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>" "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
)
target_compile_features(dd99xx_assertion INTERFACE cxx_std_23)

# The weak default failure handler (docs/assertions.md, "Handling failures").
add_library(dd99xx_assertion_default_handler STATIC src/default_handler.cpp)
set_target_properties(dd99xx_assertion_default_handler PROPERTIES EXPORT_NAME assertion_default_handler)
target_include_directories(dd99xx_assertion_default_handler PRIVATE include)
target_compile_features(dd99xx_assertion_default_handler PUBLIC cxx_std_23)

# The configuration (cache variables DD99XX_ASSERTION_*, docs/assertions.md). It is not exported: an installed
# package applies the settings of the project that uses it (see the config file).
include(cmake/dd99xx_assertion_settings.cmake)
dd99xx_assertion_settings_target(dd99xx_assertion_settings)
target_link_libraries(dd99xx_assertion INTERFACE dd99xx_assertion_default_handler $<BUILD_INTERFACE:dd99xx_assertion_settings>)

if(DD99XX_ASSERTION_INSTALL)
    set(_config_dir "${CMAKE_INSTALL_LIBDIR}/cmake/dd99xx_assertion")
    install(
        TARGETS dd99xx_assertion dd99xx_assertion_default_handler
        EXPORT dd99xx_assertion_targets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    )
    install(DIRECTORY include/ DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}" FILES_MATCHING PATTERN "*.hpp")
    install(EXPORT dd99xx_assertion_targets NAMESPACE dd99xx:: FILE dd99xx_assertionTargets.cmake DESTINATION "${_config_dir}")
    configure_package_config_file(
        cmake/dd99xx_assertionConfig.cmake.in "${CMAKE_CURRENT_BINARY_DIR}/dd99xx_assertionConfig.cmake"
        INSTALL_DESTINATION "${_config_dir}"
    )
    # 0.x releases are compatible within a minor version, later ones within a major version
    write_basic_package_version_file(
        "${CMAKE_CURRENT_BINARY_DIR}/dd99xx_assertionConfigVersion.cmake" COMPATIBILITY SameMinorVersion
    )
    install(
        FILES "${CMAKE_CURRENT_BINARY_DIR}/dd99xx_assertionConfig.cmake"
              "${CMAKE_CURRENT_BINARY_DIR}/dd99xx_assertionConfigVersion.cmake" "cmake/dd99xx_assertion_settings.cmake"
        DESTINATION "${_config_dir}"
    )
    install(FILES LICENSE NOTICE DESTINATION "${CMAKE_INSTALL_DATADIR}/doc/dd99xx_assertion")
endif()

if(DD99XX_ASSERTION_TESTS)
    enable_testing()
    add_library(dd99xx_assertion_test_check INTERFACE)
    target_include_directories(dd99xx_assertion_test_check INTERFACE test_support)

    # every header compiles on its own: one translation unit per header (fails the build, not a test)
    file(GLOB_RECURSE _headers RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}/include" CONFIGURE_DEPENDS include/*.hpp)
    set(_header_checks "")
    foreach(header IN LISTS _headers)
        string(MAKE_C_IDENTIFIER "${header}" id)
        set(src "${CMAKE_CURRENT_BINARY_DIR}/header_checks/${id}.cpp")
        file(CONFIGURE OUTPUT "${src}" CONTENT "#include <${header}>\n")
        list(APPEND _header_checks "${src}")
    endforeach()
    add_library(dd99xx_assertion_header_checks OBJECT ${_header_checks})
    target_link_libraries(dd99xx_assertion_header_checks PRIVATE dd99xx::assertion)

    foreach(
        test IN ITEMS
        tests/assertion_test.cpp
        tests/default_handler_test.cpp
    )
        get_filename_component(stem "${test}" NAME_WE)
        add_executable(dd99xx_assertion_test--${stem} "${test}")
        target_link_libraries(dd99xx_assertion_test--${stem} PRIVATE dd99xx::assertion dd99xx_assertion_test_check)
        add_test(NAME "assertion:${stem}" COMMAND dd99xx_assertion_test--${stem})
    endforeach()

    # semantics under per-kind overrides (a per-test configuration; normally configured once per build)
    add_executable(dd99xx_assertion_test--semantics_test tests/semantics_test.cpp)
    target_link_libraries(dd99xx_assertion_test--semantics_test PRIVATE dd99xx::assertion dd99xx_assertion_test_check)
    target_compile_definitions(
        dd99xx_assertion_test--semantics_test
        PRIVATE "DD99XX_ASSERT_KIND_OVERRIDES=\"element_access=ignore,null_pointer=assume,valid_range=quick,test_custom=enforce\""
    )
    add_test(NAME "assertion:semantics_test" COMMAND dd99xx_assertion_test--semantics_test)
endif()
