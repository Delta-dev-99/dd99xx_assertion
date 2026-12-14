// SPDX-FileCopyrightText: 2026 dd99
// SPDX-License-Identifier: Apache-2.0

#pragma once

// Minimal test helpers for the unit tests (`dd99_cc_component(tests = ...)` in DD99XX).
// They have no dependencies, so the same test source builds in every variant, including freestanding
// (-nostdinc). Failures are reported with __builtin_printf (no header needed; the test binary is linked
// against the C library) and through the exit status.
//
// Usage:
//     int main() {
//         DD99XX_CHECK(x == 1);
//         return DD99XX_TEST_RESULT();
//     }

extern "C" void _Exit(int) noexcept; // C library; declared here so tests need no header (works under -nostdinc)

namespace dd99xx_test
{
    inline int failures = 0;

    // Ends the test immediately with `status` (e.g. from an assertion handler, which must not return).
    [[noreturn]] inline void exit_now(int status) noexcept
    {
        ::_Exit(status);
        __builtin_unreachable();
    }

    // Keeps the computation of `value` in the program: the compiler must have produced it at this point, so the call
    // that computes it is made even when the result is otherwise unused and the function is marked
    // [[gnu::const]]/[[gnu::pure]] (whose unused calls may be removed, precondition checks included). For tests that call
    // a function only to see its precondition check fire, e.g. `dd99xx_test::keep(align_up(p, 3));`, and for
    // benchmarks. An empty asm statement that reads `value` from memory, the technique of benchmark libraries' "do not
    // optimize" helpers (GCC and Clang).
    template <class T>
    inline void keep(const T & value) noexcept
    {
        asm volatile("" : : "m"(value) : "memory");
    }

    inline void report_failure(const char * expression, const char * file, int line) noexcept
    {
        ++failures;
        __builtin_printf("%s:%d: check failed: %s\n", file, line, expression);
    }
}

#define DD99XX_CHECK(...)                                                                    \
    do {                                                                                     \
        if (!static_cast<bool>(__VA_ARGS__))                                                 \
            ::dd99xx_test::report_failure(#__VA_ARGS__, __FILE__, __LINE__);                  \
    } while (false)

#define DD99XX_TEST_RESULT() (::dd99xx_test::failures == 0 ? 0 : 1)
