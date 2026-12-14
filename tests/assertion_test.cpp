// SPDX-FileCopyrightText: 2026 dd99
// SPDX-License-Identifier: Apache-2.0

// Assertion facility: configuration logic, enforced assertions and a user-defined handler.
#include <dd99xx/assertion/assertion.hpp>
#include <dd99xx_test/check.hpp>

namespace A = dd99xx::assertion;
using A::semantic;
using A::severity;

// a component-specific kind
namespace dd99xx::assertion::kinds { struct test_component_state { static constexpr const char * name = "test_component_state"; }; }

// ---- configuration logic (compile time)
consteval A::configuration config(unsigned min_severity, bool expensive, const char * overrides = "")
{ return A::configuration{min_severity, expensive, semantic::assume, semantic::enforce, overrides}; }

using A::kinds::element_access;
using A::kinds::null_pointer;
using A::kinds::test_component_state;

static_assert(A::semantic_for<element_access>(severity::high, false, config(3, false)) == semantic::enforce);
static_assert(A::semantic_for<element_access>(severity::medium, false, config(3, false)) == semantic::assume);
static_assert(A::semantic_for<element_access>(severity::critical, true, config(3, false)) == semantic::assume);  // expensive, not enabled
static_assert(A::semantic_for<element_access>(severity::critical, true, config(3, true)) == semantic::enforce);
static_assert(A::semantic_for<element_access>(severity::critical, false, config(5, false)) == semantic::assume); // threshold "none"
// a kind override applies regardless of severity and threshold
static_assert(A::semantic_for<element_access>(severity::critical, false, config(1, true, "element_access=ignore")) == semantic::ignore);
static_assert(A::semantic_for<null_pointer>(severity::low, false, config(5, false, "element_access=ignore,null_pointer=enforce")) == semantic::enforce);
static_assert(A::semantic_for<test_component_state>(severity::low, false, config(5, false, "test_component_state=quick")) == semantic::quick_enforce);
// a different kind whose name starts with the same characters must not match
static_assert(A::semantic_for<element_access>(severity::high, false, config(3, false, "element_access_x=ignore")) == semantic::enforce);
static_assert(A::semantic_for<element_access>(severity::high, false, config(3, false, "element=ignore")) == semantic::enforce);
// the presets map to their documented thresholds (unless this build overrides them)
#if !defined(DD99XX_ASSERT_MIN_SEVERITY) && !defined(DD99XX_ASSERT_EXPENSIVE)
static_assert(A::detail::preset != 0 || (A::default_configuration.min_severity == 5 && !A::default_configuration.expensive));
static_assert(A::detail::preset != 1 || (A::default_configuration.min_severity == 4 && !A::default_configuration.expensive));
static_assert(A::detail::preset != 2 || (A::default_configuration.min_severity == 3 && !A::default_configuration.expensive));
static_assert(A::detail::preset != 3 || (A::default_configuration.min_severity == 1 && A::default_configuration.expensive));
#endif

// usable in constant expressions
constexpr int checked_div(int a, int b)
{
    DD99XX_ASSERT(assertion_test, argument_domain, high, "division by zero", b != 0);
    return a / b;
}
static_assert(checked_div(6, 3) == 2);

// ---- run time
static int evaluations = 0;
static bool count(bool value) { ++evaluations; return value; }

template <class T, class U> constexpr bool same_size() { return sizeof(T) == sizeof(U); }

// whether this build's configuration evaluates the condition of such an assertion
template <class Kind>
constexpr int evaluated(severity level, bool expensive)
{
    const semantic s = A::semantic_for<Kind>(level, expensive);
    return s == semantic::enforce || s == semantic::quick_enforce ? 1 : 0;
}

static bool equals(A::string_view s, const char * literal)
{
    unsigned i = 0;
    for (; i < s.size(); ++i) if (literal[i] == '\0' || s.data()[i] != literal[i]) return false;
    return literal[i] == '\0';
}

static int stage = 0;
static unsigned expected_line = 0;

namespace dd99xx::assertion
{
    [[noreturn]] void assertion_failed(const assertion_info & info) noexcept
    {
        const bool ok = stage == 1
            && equals(info.component, "assertion_test")
            && equals(info.kind, "element_access")
            && info.severity == severity::high
            && !info.expensive
            && equals(info.expression, "1 == 2")
            && equals(info.message, "deliberate failure")
            && info.line == expected_line
            && info.file.size() > 0;
        if (!ok) __builtin_printf("handler called with unexpected information (stage %d)\n", stage);
        dd99xx_test::exit_now(ok ? 0 : 3);
    }
}

int main()
{
    // a checked condition is evaluated exactly once, an unchecked one never (expectations follow this build's
    // configuration; the default test build checks both)
    int expected_evaluations = 0;
    DD99XX_ASSERT(assertion_test, element_access, high, "passes", count(true));
    expected_evaluations += evaluated<element_access>(severity::high, false);
    DD99XX_CHECK(evaluations == expected_evaluations);
    DD99XX_ASSERT_EXPENSIVE(assertion_test, valid_range, low, "passes", count(true));
    expected_evaluations += evaluated<A::kinds::valid_range>(severity::low, true);
    DD99XX_CHECK(evaluations == expected_evaluations);
    DD99XX_ASSERT(assertion_test, argument_domain, medium, "commas in the condition", same_size<int, int>());

    if (DD99XX_TEST_RESULT() != 0) return 1;

    // only `enforce` calls the handler
    if constexpr (A::semantic_for<element_access>(severity::high, false) != semantic::enforce)
        return 0;

    // a failing enforced assertion calls the handler, which ends the test
    stage = 1;
    expected_line = __LINE__ + 1;
    DD99XX_ASSERT(assertion_test, element_access, high, "deliberate failure", 1 == 2);
    __builtin_printf("the handler was not called\n");
    return 2;
}
