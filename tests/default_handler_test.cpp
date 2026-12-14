// SPDX-FileCopyrightText: 2026 dd99
// SPDX-License-Identifier: Apache-2.0

// The weak default handler is linked when the program does not define one.
#include <dd99xx/assertion/assertion.hpp>
#include <dd99xx_test/check.hpp>

int main()
{
    void (* handler)(const dd99xx::assertion::assertion_info &) noexcept = &dd99xx::assertion::assertion_failed;
    DD99XX_CHECK(handler != nullptr);
    DD99XX_ASSERT(assertion_test, element_access, high, "passes", true);
    return DD99XX_TEST_RESULT();
}
