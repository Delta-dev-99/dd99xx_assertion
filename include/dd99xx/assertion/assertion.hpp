// SPDX-FileCopyrightText: 2026 dd99
// SPDX-License-Identifier: Apache-2.0

#pragma once

// ********************
// *** NON STANDARD ***
// ********************
// Assertion facility.
//
// Every assertion names its *component* (the component whose code asserts), a *kind* (its purpose) and a
// *severity*:
//
//     DD99XX_ASSERT(span, element_access, high, "index out of range", index < size());
//     DD99XX_ASSERT_EXPENSIVE(algorithm, valid_range, medium, "range is not sorted", is_sorted(first, last));
//
// The component is written as a plain identifier (it is not expanded) and reaches the handler as a string, so that a
// handler can tell which component failed. A component may define short wrappers that supply its name, e.g.
//
//     #define DD99XX_SPAN_ASSERT(...) DD99XX_ASSERT(span, __VA_ARGS__)
//
// The build configuration decides, per assertion, one of four semantics:
//  - enforce:       the condition is checked; a failure calls dd99xx::assertion::assertion_failed().
//  - quick_enforce: the condition is checked; a failure traps, without calling the handler.
//  - assume:        the condition is not checked, and the compiler may assume it holds (a violation is undefined
//                   behaviour). This is the default for disabled assertions.
//  - ignore:        the condition is neither checked nor assumed.
//
// Configuration (set once per build; with Bazel and CMake through the assertion component's build settings, which
// define these macros for every target using the facility). Full documentation: docs/assertions.md.
//  - DD99XX_ASSERT_PRESET: 0 none, 1 critical, 2 hardened, 3 debug. Default: critical with NDEBUG, debug otherwise
//    (with Bazel: from the compilation mode, debug for fastbuild and dbg, critical for opt).
//      none:     nothing is enforced;
//      critical: severity critical;
//      hardened: severity high and above;
//      debug:    every severity, including expensive assertions.
//  - DD99XX_ASSERT_MIN_SEVERITY: 1 low, 2 medium, 3 high, 4 critical, 5 none. Overrides the preset's threshold.
//  - DD99XX_ASSERT_EXPENSIVE: 0 or 1. Overrides whether the preset enforces expensive assertions. An assertion is
//    expensive when checking it exceeds the complexity guarantee of the operation it protects.
//  - DD99XX_ASSERT_DISABLED_SEMANTIC: semantic of assertions that are not enforced (default 1, assume; or 0, ignore).
//  - DD99XX_ASSERT_ENFORCED_SEMANTIC: semantic of enforced assertions (default 3, enforce; or 2, quick_enforce).
//  - DD99XX_ASSERT_KIND_OVERRIDES: "kind=semantic,..." with semantic in ignore, assume, quick, enforce. Applies to a
//    whole kind regardless of severity, and takes precedence over everything above.
//
// Kinds are types in namespace dd99xx::assertion::kinds with a `name`. Components may add their own kinds there;
// their type and their name are prefixed with the component name (`allocators_double_free`, "allocators.double_free"),
// so that a kind's name never means different things in different components.

#include <dd99xx/assertion/handler.hpp>

#pragma push_macro("assertion_string_ns")
#undef assertion_string_ns

#ifdef dd99xx_string_namespace // the `vocab` part of `string` is linked (parallel and freestanding mode)
    #include <dd99xx/string/string_view.hpp>
    #define assertion_string_ns dd99xx_string_namespace
#else // hosted mode: the system library's string_view
    #include <string_view>
    #define assertion_string_ns std
#endif



namespace dd99xx::assertion
{
    using string_view = assertion_string_ns::string_view;

    enum class severity : unsigned char { low = 1, medium = 2, high = 3, critical = 4 };

    enum class semantic : unsigned char { ignore = 0, assume = 1, quick_enforce = 2, enforce = 3 };

    // Passed to the handler when an enforced assertion fails.
    struct assertion_info
    {
        string_view component;
        string_view kind;
        assertion::severity severity;
        bool expensive;
        string_view expression;
        string_view message;
        string_view file;
        unsigned line;
    };

    struct configuration
    {
        unsigned min_severity;           // enforce assertions of this severity and above (5: none)
        bool expensive;                  // whether expensive assertions are enforced
        semantic disabled;               // semantic of assertions that are not enforced
        semantic enforced;               // semantic of enforced assertions
        const char * kind_overrides;     // "kind=semantic,..."; may be empty
    };

    namespace detail
    {
        inline constexpr unsigned preset =
        #if defined(DD99XX_ASSERT_PRESET)
            DD99XX_ASSERT_PRESET;
        #elif defined(NDEBUG)
            1; // critical
        #else
            3; // debug
        #endif
        static_assert(preset <= 3, "DD99XX_ASSERT_PRESET must be 0 (none), 1 (critical), 2 (hardened) or 3 (debug)");

        consteval configuration configuration_from_macros()
        {
            constexpr unsigned preset_min_severity[] = {5, 4, 3, 1};
            constexpr bool preset_expensive[] = {false, false, false, true};
            return configuration{
            #ifdef DD99XX_ASSERT_MIN_SEVERITY
                .min_severity = DD99XX_ASSERT_MIN_SEVERITY,
            #else
                .min_severity = preset_min_severity[preset],
            #endif
            #ifdef DD99XX_ASSERT_EXPENSIVE
                .expensive = DD99XX_ASSERT_EXPENSIVE != 0,
            #else
                .expensive = preset_expensive[preset],
            #endif
            #ifdef DD99XX_ASSERT_DISABLED_SEMANTIC
                .disabled = static_cast<semantic>(DD99XX_ASSERT_DISABLED_SEMANTIC),
            #else
                .disabled = semantic::assume,
            #endif
            #ifdef DD99XX_ASSERT_ENFORCED_SEMANTIC
                .enforced = static_cast<semantic>(DD99XX_ASSERT_ENFORCED_SEMANTIC),
            #else
                .enforced = semantic::enforce,
            #endif
            #ifdef DD99XX_ASSERT_KIND_OVERRIDES
                .kind_overrides = DD99XX_ASSERT_KIND_OVERRIDES,
            #else
                .kind_overrides = "",
            #endif
            };
        }

        // compares [first, last) with the NUL-terminated `name`
        consteval bool equals(const char * first, const char * last, const char * name)
        {
            for (; first != last; ++first, ++name)
                if (*name == '\0' || *first != *name) return false;
            return *name == '\0';
        }

        consteval int semantic_from_name(const char * first, const char * last)
        {
            if (equals(first, last, "ignore")) return static_cast<int>(semantic::ignore);
            if (equals(first, last, "assume")) return static_cast<int>(semantic::assume);
            if (equals(first, last, "quick")) return static_cast<int>(semantic::quick_enforce);
            if (equals(first, last, "enforce")) return static_cast<int>(semantic::enforce);
            return -2; // invalid
        }

        // semantic configured for `kind` in "kind=semantic,...", or -1 when there is none
        consteval int kind_override(const char * overrides, const char * kind)
        {
            const char * p = overrides;
            while (*p != '\0')
            {
                const char * key = p;
                while (*p != '\0' && *p != '=' && *p != ',') ++p;
                const char * key_end = p;
                if (*p != '=') return -2; // malformed
                const char * value = ++p;
                while (*p != '\0' && *p != ',') ++p;
                const char * value_end = p;
                if (*p == ',') ++p;
                if (equals(key, key_end, kind)) return semantic_from_name(value, value_end);
            }
            return -1;
        }
    }

    namespace detail
    {
        // deliberately not constexpr: reaching it during constant evaluation is a compile-time error
        void malformed_kind_overrides();
    }

    inline constexpr configuration default_configuration = detail::configuration_from_macros();

    // Semantic of an assertion of kind `Kind`, given its severity and cost.
    template <class Kind>
    consteval semantic semantic_for(assertion::severity level, bool expensive, const configuration & config = default_configuration)
    {
        const int override_semantic = detail::kind_override(config.kind_overrides, Kind::name);
        if (override_semantic == -2) detail::malformed_kind_overrides(); // not a constant expression: compile-time error
        if (override_semantic >= 0) return static_cast<semantic>(override_semantic);
        if (static_cast<unsigned>(level) >= config.min_severity && (!expensive || config.expensive)) return config.enforced;
        return config.disabled;
    }

    namespace kinds
    {
        // accessing an element through an index, position or handle that does not refer to one
        struct element_access { static constexpr const char * name = "element_access"; };
        // a pointer that must not be null is null
        struct null_pointer { static constexpr const char * name = "null_pointer"; };
        // a range (bounds, sizes, ordering, overlap) does not satisfy the operation's requirements
        struct valid_range { static constexpr const char * name = "valid_range"; };
        // an argument outside the domain of the operation
        struct argument_domain { static constexpr const char * name = "argument_domain"; };
        // memory that does not satisfy a contract: alignment, ownership, lifetime
        struct memory_contract { static constexpr const char * name = "memory_contract"; };
        // an invariant of the library's own state: a failure is a bug in the library
        struct internal { static constexpr const char * name = "internal"; };
    }
}

#pragma pop_macro("assertion_string_ns")



// The condition is the last argument, so it may contain commas.
#define DD99XX_ASSERT(COMPONENT, KIND, SEVERITY, MESSAGE, ...) \
    DD99XX_ASSERT_IMPL_(COMPONENT, KIND, SEVERITY, false, MESSAGE, __VA_ARGS__)

#define DD99XX_ASSERT_EXPENSIVE(COMPONENT, KIND, SEVERITY, MESSAGE, ...) \
    DD99XX_ASSERT_IMPL_(COMPONENT, KIND, SEVERITY, true, MESSAGE, __VA_ARGS__)

// Unconditionally calls the handler, regardless of configuration: for operations whose specification requires the
// failure to be detected (e.g. at() when exceptions are disabled).
#define DD99XX_ASSERT_FAIL(COMPONENT, KIND, SEVERITY, MESSAGE) \
    do { \
        static constexpr ::dd99xx::assertion::assertion_info dd99xx_assertion_info_{ \
            #COMPONENT, ::dd99xx::assertion::kinds::KIND::name, ::dd99xx::assertion::severity::SEVERITY, false, \
            "", MESSAGE, __FILE__, __LINE__}; \
        ::dd99xx::assertion::assertion_failed(dd99xx_assertion_info_); \
    } while (false)

#define DD99XX_ASSERT_IMPL_(COMPONENT, KIND, SEVERITY, EXPENSIVE, MESSAGE, ...) \
    do { \
        constexpr ::dd99xx::assertion::semantic dd99xx_assertion_semantic_ = \
            ::dd99xx::assertion::semantic_for<::dd99xx::assertion::kinds::KIND>( \
                ::dd99xx::assertion::severity::SEVERITY, EXPENSIVE); \
        if constexpr (dd99xx_assertion_semantic_ == ::dd99xx::assertion::semantic::enforce) { \
            if (!static_cast<bool>(__VA_ARGS__)) [[unlikely]] { \
                /* static: built at compile time, so the checking path needs no stack frame */ \
                static constexpr ::dd99xx::assertion::assertion_info dd99xx_assertion_info_{ \
                    #COMPONENT, ::dd99xx::assertion::kinds::KIND::name, ::dd99xx::assertion::severity::SEVERITY, EXPENSIVE, \
                    #__VA_ARGS__, MESSAGE, __FILE__, __LINE__}; \
                ::dd99xx::assertion::assertion_failed(dd99xx_assertion_info_); \
            } \
        } \
        else if constexpr (dd99xx_assertion_semantic_ == ::dd99xx::assertion::semantic::quick_enforce) { \
            if (!static_cast<bool>(__VA_ARGS__)) [[unlikely]] \
                __builtin_trap(); \
        } \
        else if constexpr (dd99xx_assertion_semantic_ == ::dd99xx::assertion::semantic::assume) { \
            [[assume(static_cast<bool>(__VA_ARGS__))]]; \
        } \
    } while (false)
