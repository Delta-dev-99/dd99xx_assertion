// SPDX-FileCopyrightText: 2026 dd99
// SPDX-License-Identifier: Apache-2.0

// Semantics of disabled and overridden assertions. Built with
//   DD99XX_ASSERT_KIND_OVERRIDES="element_access=ignore,null_pointer=assume,valid_range=quick,test_custom=enforce"
#include <dd99xx/assertion/assertion.hpp>
#include <dd99xx_test/check.hpp>

namespace A = dd99xx::assertion;

namespace dd99xx::assertion::kinds { struct test_custom { static constexpr const char * name = "test_custom"; }; }

static_assert(A::semantic_for<A::kinds::element_access>(A::severity::critical, false) == A::semantic::ignore);
static_assert(A::semantic_for<A::kinds::null_pointer>(A::severity::critical, false) == A::semantic::assume);
static_assert(A::semantic_for<A::kinds::valid_range>(A::severity::low, false) == A::semantic::quick_enforce);
static_assert(A::semantic_for<A::kinds::test_custom>(A::severity::low, false) == A::semantic::enforce);

static int evaluations = 0;
static bool count(bool value) { ++evaluations; return value; }

int main()
{
    DD99XX_ASSERT(assertion_test, element_access, critical, "ignored: never evaluated", count(false));
    DD99XX_CHECK(evaluations == 0);
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wassume" // side effects in an assumption are not evaluated, which is the point here
#endif
    DD99XX_ASSERT(assertion_test, null_pointer, critical, "assumed: never evaluated", count(true));
    DD99XX_CHECK(evaluations == 0);
    DD99XX_ASSERT(assertion_test, valid_range, low, "quick: evaluated", count(true));
    DD99XX_CHECK(evaluations == 1);
    DD99XX_ASSERT(assertion_test, test_custom, low, "enforced: evaluated", count(true));
    DD99XX_CHECK(evaluations == 2);
    return DD99XX_TEST_RESULT();
}
