# Configuration of the assertion facility (docs/assertions.md) for CMake: the counterpart of the Bazel build settings,
# as cache variables, e.g. cmake -DDD99XX_ASSERTION_PRESET=hardened. They become the DD99XX_ASSERT_* macros for every
# target that uses the facility. `default` leaves a macro undefined, so the header decides (from NDEBUG: debug for
# CMake's Debug, critical for Release, RelWithDebInfo and MinSizeRel).
#
# Including this file defines (and validates) the cache variables; dd99xx_assertion_settings_target(<name>) creates an
# INTERFACE target with the corresponding definitions. Used by this component's CMakeLists.txt and by the standalone
# package's config file.
include_guard(GLOBAL)

set(_dd99_assertion_settings
    "PRESET|default|default,none,critical,hardened,debug"
    "MIN_SEVERITY|default|default,low,medium,high,critical,none"
    "EXPENSIVE|default|default,on,off"
    "DISABLED|assume|assume,ignore"
    "ENFORCED|enforce|enforce,quick")
foreach(setting IN LISTS _dd99_assertion_settings)
    string(REPLACE "|" ";" parts "${setting}")
    list(GET parts 0 key)
    list(GET parts 1 default)
    list(GET parts 2 values)
    string(REPLACE "," ";" values "${values}")
    set(DD99XX_ASSERTION_${key} "${default}" CACHE STRING "Assertion facility: ${key} (docs/assertions.md)")
    set_property(CACHE DD99XX_ASSERTION_${key} PROPERTY STRINGS ${values})
    if(NOT DD99XX_ASSERTION_${key} IN_LIST values)
        message(FATAL_ERROR "DD99XX_ASSERTION_${key}=${DD99XX_ASSERTION_${key}}: expected one of ${values}")
    endif()
endforeach()
set(DD99XX_ASSERTION_KIND_OVERRIDES "" CACHE STRING
    "Assertion facility: kind=semantic,... with semantic in ignore, assume, quick, enforce (docs/assertions.md)")

function(_dd99xx_assertion_lookup out map key)
    list(FIND map "${key}" i)
    math(EXPR i "${i} + 1")
    list(GET map ${i} value)
    set(${out} "${value}" PARENT_SCOPE)
endfunction()

function(dd99xx_assertion_settings_target target)
    set(_presets none 0 critical 1 hardened 2 debug 3)
    set(_severities low 1 medium 2 high 3 critical 4 none 5)
    set(_semantics ignore 0 assume 1 quick 2 enforce 3)
    add_library(${target} INTERFACE)
    if(NOT DD99XX_ASSERTION_PRESET STREQUAL "default")
        _dd99xx_assertion_lookup(v "${_presets}" ${DD99XX_ASSERTION_PRESET})
        target_compile_definitions(${target} INTERFACE DD99XX_ASSERT_PRESET=${v})
    endif()
    if(NOT DD99XX_ASSERTION_MIN_SEVERITY STREQUAL "default")
        _dd99xx_assertion_lookup(v "${_severities}" ${DD99XX_ASSERTION_MIN_SEVERITY})
        target_compile_definitions(${target} INTERFACE DD99XX_ASSERT_MIN_SEVERITY=${v})
    endif()
    if(NOT DD99XX_ASSERTION_EXPENSIVE STREQUAL "default")
        if(DD99XX_ASSERTION_EXPENSIVE STREQUAL "on")
            target_compile_definitions(${target} INTERFACE DD99XX_ASSERT_EXPENSIVE=1)
        else()
            target_compile_definitions(${target} INTERFACE DD99XX_ASSERT_EXPENSIVE=0)
        endif()
    endif()
    _dd99xx_assertion_lookup(v "${_semantics}" ${DD99XX_ASSERTION_DISABLED})
    target_compile_definitions(${target} INTERFACE DD99XX_ASSERT_DISABLED_SEMANTIC=${v})
    _dd99xx_assertion_lookup(v "${_semantics}" ${DD99XX_ASSERTION_ENFORCED})
    target_compile_definitions(${target} INTERFACE DD99XX_ASSERT_ENFORCED_SEMANTIC=${v})
    if(DD99XX_ASSERTION_KIND_OVERRIDES)
        string(REPLACE "," ";" items "${DD99XX_ASSERTION_KIND_OVERRIDES}")
        foreach(item IN LISTS items)
            if(NOT item MATCHES "^[A-Za-z0-9_]+=(ignore|assume|quick|enforce)$")
                message(FATAL_ERROR "invalid kind override '${item}': expected kind=semantic with semantic in "
                                    "ignore, assume, quick, enforce")
            endif()
        endforeach()
        target_compile_definitions(${target} INTERFACE
            "DD99XX_ASSERT_KIND_OVERRIDES=\"${DD99XX_ASSERTION_KIND_OVERRIDES}\"")
    endif()
endfunction()
